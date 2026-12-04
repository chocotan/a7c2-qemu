"""Select the Linux sysroot for building AArch64 guest helpers."""
import os


def aarch64_sysroot():
    host = os.uname()
    if host.sysname == 'Linux' and host.machine == 'aarch64':
        return '/'
    return '/usr/aarch64-linux-gnu'


if __name__ == '__main__':
    print(aarch64_sysroot())
