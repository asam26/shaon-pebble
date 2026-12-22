// Little-endian numbers for the byte arrays the watch stores.

function u16(bytes, value) {
  bytes.push(value & 255, (value >> 8) & 255);
}

function u32(bytes, value) {
  bytes.push(value & 255, (value >>> 8) & 255, (value >>> 16) & 255, (value >>> 24) & 255);
}

module.exports = { u16: u16, u32: u32 };
