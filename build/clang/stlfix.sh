#!/usr/bin/env bash
# build/clang/stlfix.sh -- the C++ library headers of Visual C++ 6 (P.J.
# Plauger's, 1998), edited so that clang-cl accepts them, into
# out/clang/include/ (searched before the toolchain's INCLUDE). The
# toolchain itself is not changed, and no header is committed: the edits
# are made from ext/toolchains at each build.
#
# cl 12.00 accepted code that clang (and the C++ standard) do not:
#  * a default template argument given again at the definition of a class
#    that <iosfwd> already declared with it;
#  * an explicit specialization without "template<>";
#  * in a template, an unqualified name of a dependent base (unitbuf,
#    skipws, in, out, ...) that also names a function of namespace std,
#    or that clang does not look up in the dependent base;
#  * vector<_Bool, _Bool_allocator> (the packed vector of <vector>, a
#    specialization that the game does not use), whose iterators clang
#    cannot parse: removed, vector<bool> is then the general template.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
IN=$ROOT/ext/toolchains/msvc-6.00-8966/INCLUDE
OUT=$ROOT/out/clang/include
mkdir -p "$OUT"
# the headers of the C++ library: the files without an extension
for f in "$IN"/*; do
  b=$(basename "$f")
  case "$b" in *.*) continue ;; esac
  [ -f "$f" ] || continue
  tr -d '\r' < "$f" > "$OUT/$b.tmp"
  if [ "$b" != iosfwd ]; then
    sed -i 's/^template<class _E, class _Tr = char_traits<_E> >/template<class _E, class _Tr>/' "$OUT/$b.tmp"
  fi
  sed -i -E 's/^class _CRTIMP ([a-z_]+<[^>]*>) :/template<> class _CRTIMP \1 :/' "$OUT/$b.tmp"
  sed -i -E 's/(flags\(\) & )(unitbuf|skipws|boolalpha|showbase|showpoint|showpos|uppercase|internal|left|right|dec|hex|oct|fixed|scientific|basefield|adjustfield|floatfield)\b/\1ios_base::\2/g' "$OUT/$b.tmp"
  sed -i -E 's/((==|!=) *)(oct|hex|dec|fixed|scientific|left|right|internal)\b/\1ios_base::\3/g' "$OUT/$b.tmp"
  # the openmode names (in, out, trunc, ...) in the stream templates
  sed -i -E 's/([=|] *)(in|out|trunc|app|ate|binary)\b([^_a-zA-Z(]|$)/\1ios_base::\2\3/g' "$OUT/$b.tmp"
  # the facets' ids for char are defined in libcpmt.lib: the explicit
  # instantiation declarations keep clang from defining them again
  case "$b" in
    xlocale) printf '%s\n' '_STD_BEGIN' \
      'extern template locale::id codecvt<char, char, int>::id;' '_STD_END' >> "$OUT/$b.tmp" ;;
    xlocnum) printf '%s\n' '_STD_BEGIN' \
      'extern template locale::id numpunct<char>::id;' \
      'extern template locale::id num_get<char, istreambuf_iterator<char, char_traits<char> > >::id;' \
      'extern template locale::id num_put<char, ostreambuf_iterator<char, char_traits<char> > >::id;' \
      '_STD_END' >> "$OUT/$b.tmp" ;;
  esac
  if [ "$b" = vector ]; then
    sed -i '/^class vector<_Bool, _Bool_allocator> {/,/^typedef vector<_Bool, _Bool_allocator> _Bvector;/d' "$OUT/$b.tmp"
  fi
  if cmp -s "$OUT/$b.tmp" <(tr -d '\r' < "$f"); then rm "$OUT/$b.tmp"; else mv "$OUT/$b.tmp" "$OUT/$b"; fi
done
ls "$OUT"
