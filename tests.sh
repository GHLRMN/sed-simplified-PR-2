#!/bin/sh
set -eu

test_dir=$(mktemp -d)
input="$test_dir/input file.txt"
expected="$test_dir/expected.txt"
trap 'rm -f -- "$input" "$expected"; rmdir -- "$test_dir"' EXIT

check_result()
{
    diff -u "$expected" "$input"
    printf 'Пройдено — %s\n' "$1"
}

expect_error()
{
    message=$1
    shift
    status=0
    error_output=$("$@" 2>&1 >/dev/null) || status=$?
    if [ "$status" -ne 1 ]; then
        printf 'Ожидался код выхода 1, получен %s\n' "$status" >&2
        exit 1
    fi
    if ! printf '%s\n' "$error_output" | grep -F "$message" >/dev/null; then
        printf 'Ожидалось сообщение «%s», получено «%s»\n' "$message" "$error_output" >&2
        exit 1
    fi
}

printf 'aba\naAa\n' >"$input"
printf 'aabaa\naaAaa\n' >"$expected"
./sed_simplified "$input" -r 'a' 'aa'
check_result 'замена всех совпадений с учётом регистра'

printf 'aaaaa' >"$input"
printf 'XXa' >"$expected"
./sed_simplified "$input" -r 'aa' 'X'
check_result 'неперекрывающиеся совпадения'

printf 'keep\nremove .*()\n\nlast' >"$input"
printf 'keep\n\nlast' >"$expected"
./sed_simplified "$input" -d '.*()'
check_result 'удаление строк по буквальному шаблону'

printf 'one\n\nlast' >"$input"
printf 'Начало one\nНачало \nНачало last' >"$expected"
./sed_simplified "$input" -p 'Начало '
check_result 'добавление в начало, включая пустую строку и строку без перевода'

printf 'one\n\nlast' >"$input"
printf 'one!\n!\nlast!' >"$expected"
./sed_simplified "$input" -s '!'
check_result 'добавление в конец, включая пустую строку и строку без перевода'

printf '%16384sEND\n' '' >"$input"
printf '%16384s!\n' '' >"$expected"
./sed_simplified "$input" -r 'END' '!'
check_result 'длинная строка'

: >"$input"
: >"$expected"
./sed_simplified "$input" -r 'x' 'y'
./sed_simplified "$input" -d 'x'
./sed_simplified "$input" -p 'start'
./sed_simplified "$input" -s 'end'
check_result 'пустой файл для всех команд'

printf 'unchanged\n\nlast' >"$input"
cp "$input" "$expected"
./sed_simplified "$input" -r 'missing' 'new'
./sed_simplified "$input" -d 'missing'
check_result 'отсутствие совпадений'

printf 'xcutcutZ\n' >"$input"
printf 'xZ\n' >"$expected"
./sed_simplified "$input" -r 'cut' ''
check_result 'пустая замена'

expect_error 'Пустой шаблон поиска' ./sed_simplified "$input" -r '' 'x'
expect_error 'Пустой шаблон поиска' ./sed_simplified "$input" -d ''
check_result 'ошибка пустого шаблона и сохранение исходного файла'

expect_error 'Неизвестная команда' ./sed_simplified "$input" -x 'x'
expect_error 'Неверное число аргументов' ./sed_simplified "$input" -r 'x'
expect_error 'Не удалось открыть входной файл' ./sed_simplified "$test_dir/missing.txt" -p 'x'
expect_error 'Не удалось прочитать входной файл' ./sed_simplified "$test_dir" -p 'x'
check_result 'неверные аргументы и ошибки чтения входного файла'

# Ограничение размера файла вызывает ошибку записи.
prefix=$(printf '%16384s' '')
(
    trap '' XFSZ
    ulimit -f 1
    expect_error 'Не удалось записать временный файл:' ./sed_simplified "$input" -p "$prefix"
)
check_result 'исходный файл сохранён при ошибке записи'

(
    trap '' XFSZ
    ulimit -f 0
    expect_error 'Не удалось записать временный файл при закрытии:' ./sed_simplified "$input" -p 'start'
)
check_result 'исходный файл сохранён при ошибке записи во время закрытия'

for temporary in "$test_dir"/.sed-*; do
    if [ -e "$temporary" ]; then
        printf 'Остался временный файл %s\n' "$temporary" >&2
        exit 1
    fi
done
printf 'Пройдено — временные файлы удалены\n'
