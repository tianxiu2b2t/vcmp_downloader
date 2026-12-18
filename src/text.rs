use encoding_rs::GBK;

pub fn is_valid_utf8(raw: &[u8]) -> bool {
    std::str::from_utf8(raw).is_ok()
}

fn escape_bytes(raw: &[u8]) -> String {
    const DIGITS: &[u8; 16] = b"0123456789abcdef";
    let mut out = String::new();
    for &c in raw {
        if c >= 0x20 && c < 0x7f && c != b'\\' {
            out.push(c as char);
        } else if c == b'\\' {
            out.push_str("\\\\");
        } else {
            out.push_str("\\x");
            out.push(DIGITS[(c >> 4) as usize] as char);
            out.push(DIGITS[(c & 15) as usize] as char);
        }
    }
    out
}

// Converts raw VC:MP text (UTF-8 first, then GBK/CP936) to UTF-8.
// Undecodable bytes are rendered as \xNN.
pub fn to_utf8_lossy(raw: &[u8]) -> String {
    if let Ok(s) = std::str::from_utf8(raw) {
        return s.to_string();
    }
    let (cow, _, had_errors) = GBK.decode(raw);
    if !had_errors {
        return cow.into_owned();
    }
    escape_bytes(raw)
}

pub fn escape_for_log(utf8: &str) -> String {
    const DIGITS: &[u8; 16] = b"0123456789abcdef";
    let mut out = String::new();
    for &c in utf8.as_bytes() {
        match c {
            b'\n' => out.push_str("\\n"),
            b'\r' => out.push_str("\\r"),
            b'\t' => out.push_str("\\t"),
            _ if c < 0x20 || c == 0x7f => {
                out.push_str("\\x");
                out.push(DIGITS[(c >> 4) as usize] as char);
                out.push(DIGITS[(c & 15) as usize] as char);
            }
            _ => out.push(c as char),
        }
    }
    out
}

pub fn json_escape(utf8: &str) -> String {
    let mut out = String::new();
    for &c in utf8.as_bytes() {
        match c {
            b'"' => out.push_str("\\\""),
            b'\\' => out.push_str("\\\\"),
            b'\n' => out.push_str("\\n"),
            b'\r' => out.push_str("\\r"),
            b'\t' => out.push_str("\\t"),
            _ if c < 0x20 || c == 0x7f => {
                out.push_str(&format!("\\u{:04x}", c as u32));
            }
            _ => out.push(c as char),
        }
    }
    out
}

pub fn json_string(raw: &[u8]) -> String {
    format!("\"{}\"", json_escape(&to_utf8_lossy(raw)))
}
