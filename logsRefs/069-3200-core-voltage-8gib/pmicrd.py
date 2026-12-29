import os, fcntl, ctypes as C, glob
class M(C.Structure): _fields_ = [("addr", C.c_uint16), ("flags", C.c_uint16), ("len", C.c_uint16), ("buf", C.c_void_p)]
class R(C.Structure): _fields_ = [("m", C.POINTER(M)), ("n", C.c_uint32)]
print("I2CDEV", glob.glob("/dev/i2c*")); f = os.open("/dev/i2c-8", os.O_RDWR); o = []
for r in range(0x40, 0x80):
    a = C.create_string_buffer(bytes([r]), 1); b = C.create_string_buffer(1)
    m = (M * 2)(M(0x41, 0, 1, C.addressof(a)), M(0x41, 1, 1, C.addressof(b)))
    try: fcntl.ioctl(f, 0x0707, R(m, 2)); o.append("%02x: %02x" % (r, b.raw[0]))
    except OSError as e: o.append("%02x: E%d" % (r, e.errno))
print("REGS", " ".join(o))
