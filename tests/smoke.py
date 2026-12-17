"""Синтетические BSP: границы, порядок байтов, ошибки и большой адрес."""
import argparse
import ctypes
import json
import struct
import tempfile
from pathlib import Path

from jpl_ephemeris import ephemeris


# ----------------------------------------------------------------------
# Синтетические константные полиномы Type 3 не зависят от читалки.
def make_kernel(path, segments, endian='<', offset=4096, frame=1):
    header = bytearray(1024)
    header[:8] = b'DAF/SPK '
    header[88:96] = b'LTL-IEEE' if endian == '<' else b'BIG-IEEE'
    struct.pack_into(endian + 'ii', header, 8, 2, 6)
    struct.pack_into(endian + 'iii', header, 76, 2, 2, offset // 8 + 1 + 12 * len(segments))
    summary = bytearray(1024)
    struct.pack_into(endian + 'ddd', summary, 0, 0, 0, len(segments))
    with path.open('wb') as file:
        file.write(header)
        for index, (target, center, start, stop) in enumerate(segments):
            address = offset // 8 + 1 + 12 * index
            struct.pack_into(endian + 'ddiiiiii', summary, 24 + 40 * index,
                             start, stop, target, center, frame, 3, address, address + 11)
            file.seek(offset + 96 * index)
            file.write(struct.pack(endian + '12d', (start + stop) / 2, (stop - start) / 2,
                                   1, 2, 3, 4, 5, 6, start, stop - start, 8, 1))
        file.seek(1024)
        file.write(summary)


# Убеждается, что операция завершается именно ожидаемой ошибкой.
def expect_error(exception, operation):
    try:
        operation()
    except exception:
        return
    raise AssertionError('expected error was not raised')


# ----------------------------------------------------------------------
# Проверяет API Python и, при наличии, самостоятельную библиотеку C.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--library', type=Path)
    parser.add_argument('--sparse', action='store_true')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        little, big, left, right = [root / (name + '.bsp') for name in ('little','big','left','right')]
        make_kernel(little, [(123,0,-10,10)])
        make_kernel(big, [(123,0,-10,10)], endian='>')
        make_kernel(left, [(123,0,-10,0),(321,999,-10,10),(555,0,-10,-1),(44,45,-10,10),(45,44,-10,10)])
        make_kernel(right, [(123,0,0,10),(555,0,1,10)])
        expected = (1,2,3,4,5,6)
        assert ephemeris([little]).state(123,0) == expected
        assert ephemeris([big],memory_limit=0).state(123,0) == expected
        engine = ephemeris([left,right],memory_limit=0)
        engine.require_coverage(123,-10,10)
        expect_error(LookupError,lambda:engine.require_coverage(555,-5,5))
        expect_error(LookupError,lambda:engine.require_coverage(321,-5,5))
        expect_error(LookupError,lambda:engine.state(123,11))
        expect_error(RuntimeError,lambda:engine.state(44,0))
        expect_error(RuntimeError,lambda:engine.state(123,float('nan')))
        broken = root/'broken.bsp'
        broken.write_bytes(b'not a kernel')
        expect_error(RuntimeError,lambda:engine.load(broken))
        unsupported = root/'unsupported.bsp'
        make_kernel(unsupported,[(123,0,-10,10)],frame=2)
        expect_error(RuntimeError,lambda:ephemeris([unsupported]).state(123,0))
        if args.sparse:
            sparse = root/'sparse.bsp'
            make_kernel(sparse,[(123,0,-10,10)],offset=2**31+65536)
            assert ephemeris([sparse]).state(123,0) == expected
        if args.library:
            lib = ctypes.CDLL(str(args.library.resolve()))
            lib.jpl_create.argtypes = [ctypes.c_void_p]
            lib.jpl_create.restype = ctypes.c_void_p
            lib.jpl_load.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_uint64]
            lib.jpl_state.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_double, ctypes.POINTER(ctypes.c_double)]
            lib.jpl_destroy.argtypes = [ctypes.c_void_p]
            context = lib.jpl_create(None)
            assert context
            try:
                assert lib.jpl_load(context,str(little).encode(),0) == 0
                values = (ctypes.c_double * 6)()
                assert lib.jpl_state(context,123,0,values) == 0
                assert tuple(values) == expected
                assert lib.jpl_state(context,123,11,values) == 2
            finally:
                lib.jpl_destroy(context)
        print(json.dumps({'synthetic': 'PASS', 'sparse': args.sparse,
                          'c_abi': bool(args.library), 'orientation':engine.orientation_model()}))
        del engine


if __name__ == '__main__':
    main()
