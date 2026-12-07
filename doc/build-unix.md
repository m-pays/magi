Copyright (c) 2009-2012 Bitcoin Developers

Copyright (c) 2014-2026 Magi Developers

Distributed under the MIT/X11 software license, see the accompanying file license.txt or http://www.opensource.org/licenses/mit-license.php. This product includes software developed by the OpenSSL Project for use in the OpenSSL Toolkit (http://www.openssl.org/).  This product includes cryptographic software written by Eric Young (eay@cryptsoft.com) and UPnP
software written by Thomas Bernard.

UNIX BUILD NOTES
================

The following steps build the Magi daemon, `magid`, and the Qt wallet, `magi-qt`, on the new system like Ubuntu 26.04. It is recommeded to use Berkeley DB 4.8 (see the following instructions).

Step 1: install the packages
----------------------------

```bash
sudo apt install build-essential wget libssl-dev libboost-all-dev libgmp-dev zlib1g-dev \
    qtbase5-dev qttools5-dev-tools libqrencode-dev
```

Skip `qtbase5-dev`, `qttools5-dev-tools` and `libqrencode-dev` if you only want the daemon.

Step 2: build Berkeley DB 4.8
-----------------------------

This installs Berkeley DB in `$HOME/db48`, so `make install` does not need `sudo`.

```bash
BDB_PREFIX="$HOME/db48"
wget 'http://download.oracle.com/berkeley-db/db-4.8.30.NC.tar.gz'
echo '12edc0df75bf9abd7f82f821795bcee50f42cb2e5f76a6a281b85732798364ef  db-4.8.30.NC.tar.gz' | sha256sum -c
tar -xzf db-4.8.30.NC.tar.gz
sed -i 's/__atomic_compare_exchange/__atomic_compare_exchange_db/g' db-4.8.30.NC/dbinc/atomic.h
cd db-4.8.30.NC/build_unix
CFLAGS=-std=gnu89 CXXFLAGS=-std=gnu++98 \
    ../dist/configure --disable-shared --enable-cxx --disable-replication --with-pic --prefix="$BDB_PREFIX"
make -j"$(nproc)"
make install
cd ../..
```

Step 3: build the daemon
------------------------

```bash
cd magi/src
make -f makefile.unix -j"$(nproc)" \
    USE_UPNP=- \
    BDB_INCLUDE_PATH="$BDB_PREFIX/include" \
    BDB_LIB_PATH="$BDB_PREFIX/lib" \
    BDB_LIB_SUFFIX=-4.8 \
    BOOST_SYSTEM_LIB= \
    magid
strip magid
cd ../..
```

The daemon is in `magi/src/magid`.

Step 4: build the Qt wallet
---------------------------

```bash
mkdir -p magi/build-qt
cd magi/build-qt
/usr/lib/qt5/bin/qmake ../magi-qt.pro \
    USE_UPNP=- \
    USE_QRCODE=1 \
    BDB_INCLUDE_PATH="$BDB_PREFIX/include" \
    BDB_LIB_PATH="$BDB_PREFIX/lib" \
    BDB_LIB_SUFFIX=-4.8 \
    BOOST_SYSTEM_LIB=-
make -j"$(nproc)"
strip magi-qt
cd ../..
```

The wallet is ub `magi/build-qt/magi-qt`.

Step 5: run the magi wallet
------------------------

Create `~/.magi/magi.conf`:

```
rpcuser=magirpc
rpcpassword=<a long random password>
```

Run:

```bash
magi/src/magid -daemon
magi/src/magid getinfo
magi/src/magid stop
magi/build-qt/magi-qt
```

Both use `~/.magi` unless you pass `-datadir=<folder>`.

Other platforms
---------------

The source also builds against the libraries in old OS like Ubuntu 16.04 (GCC 5, OpenSSL 1.0.2, Boost 1.58). Older compilers need `CXXFLAGS=-std=gnu++11` passed to `make` in step 3.

On aarch64 the build detects the CPU and skips the x86-only `-msse2` flag. For armv6l or armv7l, add `xCPUARCH=armv6l` or `xCPUARCH=armv7l` to the `make` commands in steps 3.

On *BSD, install libexecinfo, which provides the backtrace facility.

Security
--------
To help make your bitcoin installation more secure by making certain attacks impossible to
exploit even if a vulnerability is found, you can take the following measures:

* Position Independent Executable
    Build position independent code to take advantage of Address Space Layout Randomization
    offered by some kernels. An attacker who is able to cause execution of code at an arbitrary
    memory location is thwarted if he doesn't know where anything useful is located.
    The stack and heap are randomly located by default but this allows the code section to be
    randomly located as well.

    On an Amd64 processor where a library was not compiled with -fPIC, this will cause an error
    such as: "relocation R_X86_64_32 against `......' can not be used when making a shared object;"

    To build with PIE, use:
    make -f makefile.unix ... -e PIE=1

    To test that you have built PIE executable, install scanelf, part of paxutils, and use:
    scanelf -e ./bitcoin

    The output should contain:
     TYPE
    ET_DYN

* Non-executable Stack
    If the stack is executable then trivial stack based buffer overflow exploits are possible if
    vulnerable buffers are found. By default, bitcoin should be built with a non-executable stack
    but if one of the libraries it uses asks for an executable stack or someone makes a mistake
    and uses a compiler extension which requires an executable stack, it will silently build an
    executable without the non-executable stack protection.

    To verify that the stack is non-executable after compiling use:
    scanelf -e ./bitcoin

    the output should contain:
    STK/REL/PTL
    RW- R-- RW-

    The STK RW- means that the stack is readable and writeable but not executable.
