#!/bin/bash
builddir=`dirname "$0"`
GCONV_PATH="${builddir}/iconvdata"

usage () {
cat << EOF
Usage: $0 [OPTIONS] <program> [ARGUMENTS...]

  --tool=TOOL  Run with the specified TOOL. It can be strace, rpctrace,
               valgrind or container. The container will run within
               support/test-container.  For strace and valgrind,
               additional arguments can be passed after the tool name.
EOF

  exit 1
}

toolname=default
while test $# -gt 0 ; do
  case "$1" in
    --tool=*)
      toolname="${1:7}"
      shift
      ;;
    --*)
      usage
      ;;
    *)
      break
      ;;
  esac
done

if test $# -eq 0 ; then
  usage
fi

case "$toolname" in
  default)
    exec   env GCONV_PATH="${builddir}"/iconvdata LOCPATH="${builddir}"/localedata LC_ALL=C  "${builddir}"/elf/ld-linux-x86-64.so.2 --library-path "${builddir}":"${builddir}"/math:"${builddir}"/elf:"${builddir}"/dlfcn:"${builddir}"/nss:"${builddir}"/nis:"${builddir}"/rt:"${builddir}"/resolv:"${builddir}"/mathvec:"${builddir}"/support:"${builddir}"/misc:"${builddir}"/debug:"${builddir}"/nptl:/usr/lib/gcc/x86_64-linux-gnu/13/../../../x86_64-linux-gnu/:/usr/lib/gcc/x86_64-linux-gnu/13/../../../x86_64-linux-gnu/ ${1+"$@"}
    ;;
  strace*)
    exec $toolname  -EGCONV_PATH=/home/sebuns/workspace/ModuledMalloc/glibc/build/iconvdata  -ELOCPATH=/home/sebuns/workspace/ModuledMalloc/glibc/build/localedata  -ELC_ALL=C  /home/sebuns/workspace/ModuledMalloc/glibc/build/elf/ld-linux-x86-64.so.2 --library-path /home/sebuns/workspace/ModuledMalloc/glibc/build:/home/sebuns/workspace/ModuledMalloc/glibc/build/math:/home/sebuns/workspace/ModuledMalloc/glibc/build/elf:/home/sebuns/workspace/ModuledMalloc/glibc/build/dlfcn:/home/sebuns/workspace/ModuledMalloc/glibc/build/nss:/home/sebuns/workspace/ModuledMalloc/glibc/build/nis:/home/sebuns/workspace/ModuledMalloc/glibc/build/rt:/home/sebuns/workspace/ModuledMalloc/glibc/build/resolv:/home/sebuns/workspace/ModuledMalloc/glibc/build/mathvec:/home/sebuns/workspace/ModuledMalloc/glibc/build/support:/home/sebuns/workspace/ModuledMalloc/glibc/build/misc:/home/sebuns/workspace/ModuledMalloc/glibc/build/debug:/home/sebuns/workspace/ModuledMalloc/glibc/build/nptl:/usr/lib/gcc/x86_64-linux-gnu/13/../../../x86_64-linux-gnu/:/usr/lib/gcc/x86_64-linux-gnu/13/../../../x86_64-linux-gnu/ ${1+"$@"}
    ;;
  rpctrace)
    exec rpctrace  -EGCONV_PATH=/home/sebuns/workspace/ModuledMalloc/glibc/build/iconvdata  -ELOCPATH=/home/sebuns/workspace/ModuledMalloc/glibc/build/localedata  -ELC_ALL=C  /home/sebuns/workspace/ModuledMalloc/glibc/build/elf/ld-linux-x86-64.so.2 --library-path /home/sebuns/workspace/ModuledMalloc/glibc/build:/home/sebuns/workspace/ModuledMalloc/glibc/build/math:/home/sebuns/workspace/ModuledMalloc/glibc/build/elf:/home/sebuns/workspace/ModuledMalloc/glibc/build/dlfcn:/home/sebuns/workspace/ModuledMalloc/glibc/build/nss:/home/sebuns/workspace/ModuledMalloc/glibc/build/nis:/home/sebuns/workspace/ModuledMalloc/glibc/build/rt:/home/sebuns/workspace/ModuledMalloc/glibc/build/resolv:/home/sebuns/workspace/ModuledMalloc/glibc/build/mathvec:/home/sebuns/workspace/ModuledMalloc/glibc/build/support:/home/sebuns/workspace/ModuledMalloc/glibc/build/misc:/home/sebuns/workspace/ModuledMalloc/glibc/build/debug:/home/sebuns/workspace/ModuledMalloc/glibc/build/nptl:/usr/lib/gcc/x86_64-linux-gnu/13/../../../x86_64-linux-gnu/:/usr/lib/gcc/x86_64-linux-gnu/13/../../../x86_64-linux-gnu/ ${1+"$@"}
    ;;
  valgrind*)
    exec env GCONV_PATH=/home/sebuns/workspace/ModuledMalloc/glibc/build/iconvdata LOCPATH=/home/sebuns/workspace/ModuledMalloc/glibc/build/localedata LC_ALL=C $toolname  /home/sebuns/workspace/ModuledMalloc/glibc/build/elf/ld-linux-x86-64.so.2 --library-path /home/sebuns/workspace/ModuledMalloc/glibc/build:/home/sebuns/workspace/ModuledMalloc/glibc/build/math:/home/sebuns/workspace/ModuledMalloc/glibc/build/elf:/home/sebuns/workspace/ModuledMalloc/glibc/build/dlfcn:/home/sebuns/workspace/ModuledMalloc/glibc/build/nss:/home/sebuns/workspace/ModuledMalloc/glibc/build/nis:/home/sebuns/workspace/ModuledMalloc/glibc/build/rt:/home/sebuns/workspace/ModuledMalloc/glibc/build/resolv:/home/sebuns/workspace/ModuledMalloc/glibc/build/mathvec:/home/sebuns/workspace/ModuledMalloc/glibc/build/support:/home/sebuns/workspace/ModuledMalloc/glibc/build/misc:/home/sebuns/workspace/ModuledMalloc/glibc/build/debug:/home/sebuns/workspace/ModuledMalloc/glibc/build/nptl:/usr/lib/gcc/x86_64-linux-gnu/13/../../../x86_64-linux-gnu/:/usr/lib/gcc/x86_64-linux-gnu/13/../../../x86_64-linux-gnu/ ${1+"$@"}
    ;;
  container)
    exec env GCONV_PATH=/home/sebuns/workspace/ModuledMalloc/glibc/build/iconvdata LOCPATH=/home/sebuns/workspace/ModuledMalloc/glibc/build/localedata LC_ALL=C  /home/sebuns/workspace/ModuledMalloc/glibc/build/elf/ld-linux-x86-64.so.2 --library-path /home/sebuns/workspace/ModuledMalloc/glibc/build:/home/sebuns/workspace/ModuledMalloc/glibc/build/math:/home/sebuns/workspace/ModuledMalloc/glibc/build/elf:/home/sebuns/workspace/ModuledMalloc/glibc/build/dlfcn:/home/sebuns/workspace/ModuledMalloc/glibc/build/nss:/home/sebuns/workspace/ModuledMalloc/glibc/build/nis:/home/sebuns/workspace/ModuledMalloc/glibc/build/rt:/home/sebuns/workspace/ModuledMalloc/glibc/build/resolv:/home/sebuns/workspace/ModuledMalloc/glibc/build/mathvec:/home/sebuns/workspace/ModuledMalloc/glibc/build/support:/home/sebuns/workspace/ModuledMalloc/glibc/build/misc:/home/sebuns/workspace/ModuledMalloc/glibc/build/debug:/home/sebuns/workspace/ModuledMalloc/glibc/build/nptl:/usr/lib/gcc/x86_64-linux-gnu/13/../../../x86_64-linux-gnu/:/usr/lib/gcc/x86_64-linux-gnu/13/../../../x86_64-linux-gnu/ /home/sebuns/workspace/ModuledMalloc/glibc/build/support/test-container env GCONV_PATH=/home/sebuns/workspace/ModuledMalloc/glibc/build/iconvdata LOCPATH=/home/sebuns/workspace/ModuledMalloc/glibc/build/localedata LC_ALL=C  /home/sebuns/workspace/ModuledMalloc/glibc/build/elf/ld-linux-x86-64.so.2 --library-path /home/sebuns/workspace/ModuledMalloc/glibc/build:/home/sebuns/workspace/ModuledMalloc/glibc/build/math:/home/sebuns/workspace/ModuledMalloc/glibc/build/elf:/home/sebuns/workspace/ModuledMalloc/glibc/build/dlfcn:/home/sebuns/workspace/ModuledMalloc/glibc/build/nss:/home/sebuns/workspace/ModuledMalloc/glibc/build/nis:/home/sebuns/workspace/ModuledMalloc/glibc/build/rt:/home/sebuns/workspace/ModuledMalloc/glibc/build/resolv:/home/sebuns/workspace/ModuledMalloc/glibc/build/mathvec:/home/sebuns/workspace/ModuledMalloc/glibc/build/support:/home/sebuns/workspace/ModuledMalloc/glibc/build/misc:/home/sebuns/workspace/ModuledMalloc/glibc/build/debug:/home/sebuns/workspace/ModuledMalloc/glibc/build/nptl:/usr/lib/gcc/x86_64-linux-gnu/13/../../../x86_64-linux-gnu/:/usr/lib/gcc/x86_64-linux-gnu/13/../../../x86_64-linux-gnu/ ${1+"$@"}
    ;;
  *)
    usage
    ;;
esac
