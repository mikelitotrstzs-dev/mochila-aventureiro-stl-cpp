#!/bin/sh 
set -eu
mkdir -p build
for entrada in exemplos/*.txt; do
    nome=$(basename "$entrada" .txt)
    arquivo="build/$nome.dados.txt"
    rm -f "$arquivo"
    ./sistema "$arquivo" < "$entrada" > "build/$nome.saida"
    if [ "$nome" = "persistencia" ]; then
        printf '6\n9\n0\n' | ./sistema "$arquivo" >> "build/$nome.saida"
    fi
    while IFS= read -r esperado; do
        [ -z "$esperado" ] || grep -Fq "$esperado" "build/$nome.saida"
    done < "exemplos/$nome.esperado"
done
printf '%s\n' '3 suites C++ e cenarios: OK'

