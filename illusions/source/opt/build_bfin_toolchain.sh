set -e
# Before (v0.8's notes, 2026-12-17; the whole build took about 25 min on 2 cores):
#   apt-get install -y libgmp-dev libmpfr-dev libmpc-dev flex texinfo bison
#   mkdir -p /home/claude/bfin/src && cd /home/claude/bfin/src && git init -q . \
#     && git remote add origin https://github.com/deanm1278/blackfin-plus-gnu \
#     && git fetch --depth 1 origin e4408a15b9be6cd911283f103a1a3f69e9a6b8c0 && git checkout -q FETCH_HEAD
#   open-xy's patches (open-field-main/open-xy/tools/gcc/patches) in /home/claude/bfin/tools/gcc/patches
src=/home/claude/bfin/src; out=/home/claude/bfin/tc; work=/home/claude/bfin/work; repo=/home/claude/bfin
rm -rf $work; mkdir -p $work $out; export PATH="$out/bin:/usr/bin:/bin"; jobs=2
for patch in $repo/tools/gcc/patches/0001-*.patch $repo/tools/gcc/patches/macos/0003-*.patch; do
  git -C $src apply --ignore-whitespace -R --check $patch 2>/dev/null || git -C $src apply --ignore-whitespace $patch; done
find $src/binutils-gdb $src/gcc -type f \( -name '*.sh' -o -name install-sh -o -name mkinstalldirs -o -name move-if-change -o -name missing -o -name ylwrap -o -name depcomp -o -name genmultilib \) -exec chmod +x {} +
mkdir $work/binutils && cd $work/binutils
$src/binutils-gdb/configure --target=bfin-elf --prefix=$out --disable-werror --disable-nls --disable-gdb --disable-sim --disable-gprof --disable-gold --without-zlib --without-zstd CFLAGS=-O2 CXXFLAGS=-O2 MAKEINFO=true >/dev/null
make -j$jobs all-binutils all-gas all-ld MAKEINFO=true >/dev/null 2>&1
for dir in binutils gas ld; do make -C $dir install-exec MAKEINFO=true >/dev/null; done
echo BINUTILS-DONE
mkdir $work/gcc && cd $work/gcc
$src/gcc/configure --target=bfin-elf --prefix=$out --enable-languages=c,c++ --without-headers --with-newlib --disable-shared --disable-threads --disable-libssp --disable-libquadmath --disable-libgomp --disable-libatomic --disable-nls --disable-werror --disable-multilib --disable-lto --without-isl --disable-plugin --disable-bootstrap CC=gcc CXX=g++ CFLAGS="-O2 -std=gnu11" CXXFLAGS="-O2 -std=gnu++14 -Wno-narrowing" MAKEINFO=true >/dev/null
make -j$jobs all-gcc MAKEINFO=true >/tmp/gccmake.log 2>&1 || { cp gcc/tm.texi $src/gcc/gcc/doc/tm.texi; make -j$jobs all-gcc MAKEINFO=true >>/tmp/gccmake.log 2>&1; }
make install-gcc MAKEINFO=true >/dev/null
echo GCC-DONE
# v0.8 (2026-12-17): the GNU Blackfin simulator from the same sources (opt/asm's proof and benchmarks). Its
# sim/bfin/linux-targ-map.h puts SIGSTKSZ in a constant table, which newer glibc no longer allows (SIGSTKSZ is a call
# there): that one entry gets 8192. Only that use: a blind replace of every SIGSTKSZ breaks its #ifdef.
sed -i 's/{ "SIGSTKSZ", SIGSTKSZ, TARGET_LINUX_SIGSTKSZ }/{ "SIGSTKSZ", 8192, TARGET_LINUX_SIGSTKSZ }/' $src/binutils-gdb/sim/bfin/linux-targ-map.h
mkdir -p $work/sim && cd $work/sim
$src/binutils-gdb/configure --target=bfin-elf --enable-sim --disable-gdb --disable-werror --disable-nls --without-zlib --without-zstd CFLAGS=-O2 MAKEINFO=true >/dev/null
make -j$jobs all-sim MAKEINFO=true >/tmp/simmake.log 2>&1
test -x $work/sim/sim/bfin/run && echo SIM-DONE
