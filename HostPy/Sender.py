import argparse
import serial
import struct
import time
import zlib

SOF = 0xAA
EOF = 0xBB

PKT_CMD     = 0
PKT_DATA    = 1
PKT_HEADER  = 2
PKT_RESP    = 3

CMD_START = 0
CMD_END   = 1
CMD_ABORT = 2

ACK  = 0x00
NACK = 0x01

MAX_DATA = 1024  # ETX_OTA_DATA_MAX_SIZE in your header


def build_cmd(cmd: int, crc: int = 0) -> bytes:
    # ETX_OTA_COMMAND_: sof(1), type(1), len(2), cmd(1), crc(4), eof(1)
    return struct.pack("<BBHBI B", SOF, PKT_CMD, 1, cmd, crc, EOF)


def build_header(pkg_size: int, pkg_crc: int = 0, r1: int = 0, r2: int = 0, crc: int = 0) -> bytes:
    # ETX_OTA_HEADER_: sof(1), type(1), len(2), meta(16), crc(4), eof(1)
    meta = struct.pack("<IIII", pkg_size, pkg_crc, r1, r2)
    return struct.pack("<BBH", SOF, PKT_HEADER, 16) + meta + struct.pack("<I B", crc, EOF)


def build_data(chunk: bytes, crc: int = 0) -> bytes:
    # Data packet: sof(1), type(1), len(2), data(n), crc(4), eof(1)
    return struct.pack("<BBH", SOF, PKT_DATA, len(chunk)) + chunk + struct.pack("<I B", crc, EOF)


def read_exact(ser: serial.Serial, n: int) -> bytes:
    data = ser.read(n)
    if len(data) != n:
        raise TimeoutError(f"Timeout while reading {n} bytes (got {len(data)})")
    return data


def read_response(ser: serial.Serial, timeout_s: float = 5.0) -> int:
    """
    Reads ETX_OTA_RESP_:
      sof(1), type(1), len(2), status(1), crc(4), eof(1) = 10 bytes
    Tries to resync by searching for SOF.
    """
    t0 = time.time()
    while True:
        if time.time() - t0 > timeout_s:
            raise TimeoutError("Timeout waiting for ACK/NACK response")

        b = ser.read(1)
        if not b:
            continue

        if b[0] != SOF:
            continue

        rest = read_exact(ser, 9)  # remaining bytes
        pkt_type = rest[0]
        data_len = struct.unpack_from("<H", rest, 1)[0]
        status   = rest[3]
        # crc = rest[4:8] (ignored)
        eof = rest[8]

        if pkt_type != PKT_RESP or eof != EOF or data_len != 1:
            # Not a valid response, keep trying to resync
            continue

        return status


def send_and_wait_ack(ser: serial.Serial, payload: bytes, resp_timeout_s: float = 10.0):
    ser.write(payload)
    ser.flush()
    st = read_response(ser, timeout_s=resp_timeout_s)
    if st == ACK:
        return
    raise RuntimeError("STM32 replied NACK")


def main():
    ap = argparse.ArgumentParser(description="Send .bin using EmbeTronicX ETX OTA UART protocol (USART3).")
    ap.add_argument("--port", required=True, help="COM port (e.g., COM7) or /dev/ttyUSB0")
    ap.add_argument("--baud", type=int, default=115200, help="Baudrate (default: 115200)")
    ap.add_argument("--bin",  required=True, help="Path to application .bin file")
    ap.add_argument("--chunk", type=int, default=MAX_DATA, help="Chunk size (<=1024 recommended)")
    ap.add_argument("--use-crc32", action="store_true",
                    help="Fill header package_crc with CRC32 of the bin (STM32 code currently doesn't verify it)")
    ap.add_argument("--start-delay", type=float, default=0.5,
                    help="Delay after opening port to allow MCU to boot (default 0.5s)")
    args = ap.parse_args()

    if args.chunk <= 0 or args.chunk > MAX_DATA:
        raise ValueError("chunk must be 1..1024")

    with open(args.bin, "rb") as f:
        fw = f.read()

    pkg_size = len(fw)
    pkg_crc = zlib.crc32(fw) & 0xFFFFFFFF if args.use_crc32 else 0

    print(f"BIN: {args.bin}")
    print(f"Size: {pkg_size} bytes")
    print(f"Header CRC field: {pkg_crc:#010x} (verification is TODO in your STM32 code)")

    ser = serial.Serial(args.port, args.baud, timeout=0.2)
    try:
        # optional: prevent some adapters from toggling reset lines
        try:
            ser.setDTR(False)
            ser.setRTS(False)
        except Exception:
            pass

        time.sleep(args.start_delay)
        ser.reset_input_buffer()
        ser.reset_output_buffer()

        print("1) Sending START...")
        send_and_wait_ack(ser, build_cmd(CMD_START), resp_timeout_s=10.0)

        print("2) Sending HEADER...")
        send_and_wait_ack(ser, build_header(pkg_size, pkg_crc, 0, 0, 0), resp_timeout_s=10.0)

        print("3) Sending DATA...")
        sent = 0
        total = pkg_size
        idx = 0
        while idx < total:
            chunk = fw[idx: idx + args.chunk]
            send_and_wait_ack(ser, build_data(chunk, 0), resp_timeout_s=10.0)
            idx += len(chunk)
            sent = idx
            if (sent % (64 * 1024)) == 0 or sent == total:
                print(f"   sent {sent}/{total}")

        print("4) Sending END...")
        send_and_wait_ack(ser, build_cmd(CMD_END), resp_timeout_s=10.0)

        print("✅ OTA DONE (START->HEADER->DATA->END all ACKed)")

    finally:
        ser.close()


if __name__ == "__main__":
    main()
