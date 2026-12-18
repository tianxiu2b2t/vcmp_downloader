// Receive side of SLikeNet's FileListTransfer plugin.
use crate::stream::bitstream::BitReader;
use crate::stream::string_codec::decode_string;

#[derive(Clone, Debug)]
pub struct ReceivedFile {
    pub name: Vec<u8>,
    pub data: Vec<u8>,
}

pub struct FileListReceiver {
    active: bool,
    set_id: u16,
    expected_count: u32,
    received_files: u32,
    got_header: bool,
    pub done: bool,
}

impl FileListReceiver {
    pub fn new() -> Self {
        Self {
            active: false,
            set_id: 0,
            expected_count: 0,
            received_files: 0,
            got_header: false,
            done: false,
        }
    }

    pub fn start_batch(&mut self) {
        self.active = true;
        self.got_header = false;
        self.expected_count = 0;
        self.received_files = 0;
        self.done = false;
    }

    pub fn set_id(&self) -> u16 {
        self.set_id
    }

    pub fn expected_count(&self) -> u32 {
        self.expected_count
    }

    // Returns true when the set is considered complete.
    pub fn handle_header(&mut self, data: &[u8]) -> bool {
        let mut br = BitReader::new(data);
        if br.read_u8().is_none() {
            return self.done;
        }
        let set_id = match br.read_u16() {
            Some(v) => v,
            None => return self.done,
        };
        let anything = match br.read_bit() {
            Some(v) => v,
            None => return self.done,
        };
        self.set_id = set_id;
        self.active = true;
        if anything {
            let count = match br.read_compressed_u32() {
                Some(v) => v,
                None => return self.done,
            };
            let _total_len = match br.read_compressed_u32() {
                Some(v) => v,
                None => return self.done,
            };
            self.expected_count = count;
            self.received_files = 0;
            self.got_header = true;
            self.done = count == 0;
        } else {
            self.done = true;
        }
        self.done
    }

    pub fn handle_file(&mut self, data: &[u8]) -> Option<ReceivedFile> {
        let mut br = BitReader::new(data);
        br.read_u8()?;
        // FileListNodeContext: op (u8) + three u32 big-endian fields.
        br.read_u8()?;
        br.read_u32()?;
        br.read_u32()?;
        br.read_u32()?;
        let _set_id = br.read_u16()?;
        let name = decode_string(&mut br, 512)?;
        let _file_index = br.read_compressed_u32()?;
        let file_len = br.read_compressed_u32()? as usize;
        br.align_read();
        if file_len > 512 * 1024 * 1024 {
            return None;
        }
        let data_bytes = br.read_bytes(file_len)?;
        self.received_files = self.received_files.saturating_add(1);
        if self.expected_count > 0 && self.received_files >= self.expected_count {
            self.done = true;
        }
        Some(ReceivedFile { name, data: data_bytes })
    }

    pub fn is_active(&self) -> bool {
        self.active
    }

    pub fn got_header(&self) -> bool {
        self.got_header
    }
}
