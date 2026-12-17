set -eu

program=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
file="$tmp/input.txt"

check() {
    printf '%b' "$1" > "$file"
    printf '%b' "$2" > "$tmp/expected"
    shift 2
    "$program" "$file" "$@"
    diff -u "$tmp/expected" "$file"
}

check 'aaa\n' 'Xa\n' -r aa X
check 'aba' 'aabaa' -r a aa
check 'a.*()A' 'aXA' -r '.*()' X
check 'aAa' 'A' -r a ''
check 'abc' 'abc' -r X Y
check 'a\n\nlast' '> a\n> \n> last' -p '> '
check 'a\n\nlast' 'a!\n!\nlast!' -s '!'
check 'debug\nDEBUG\n\n1debug2' 'DEBUG\n\n' -d debug
check '' '' -p hello
check '' '' -s hello
check '' '' -d x
check '' '' -r x y
check 'Привет\n' 'начало: Привет\n' -p 'начало: '
check 'abc\n' 'abc\n' -s ''

printf 'keep unchanged\n' > "$file"
cp "$file" "$tmp/expected"

expect_error() {
    status=0
    "$@" > "$tmp/stdout" 2> "$tmp/stderr" || status=$?
    test "$status" -eq 1
    test -s "$tmp/stderr"
    diff -u "$tmp/expected" "$file"
}

expect_error "$program" "$file" -r "" x
expect_error "$program" "$file" -d ""
expect_error "$program" "$file" -r x
expect_error "$program" "$file" -p x y
expect_error "$program" "$file" -q x
expect_error "$program" "$file"
expect_error "$program" "$tmp/missing" -d x

large=$(awk 'BEGIN { for (i = 0; i < 16384; ++i) printf "x" }')
(
    trap '' XFSZ
    ulimit -f 1
    expect_error "$program" "$file" -r keep "$large"
)
set -- "$tmp"/.sed_simplified.*
test ! -e "$1"

awk 'BEGIN { for (i = 0; i < 100000; ++i) printf "a"; printf "42" }' > "$file"
sed 's/42/N/g' "$file" > "$tmp/expected"
"$program" "$file" -r 42 N
diff -u "$tmp/expected" "$file"
printf 'Все проверки пройдены\n'
