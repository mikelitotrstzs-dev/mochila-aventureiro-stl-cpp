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
        [ "$(grep -Fc 'Cadastro codigo=10 quantidade=1' "build/$nome.saida")" -eq 2 ]
        [ "$(grep -Fc 'Coleta codigo=10 quantidade=2' "build/$nome.saida")" -eq 2 ]
    fi
    while IFS= read -r esperado; do
        [ -z "$esperado" ] || grep -Fq "$esperado" "build/$nome.saida"
    done < "exemplos/$nome.esperado"
done
printf '%s\n' '3 suites C++ e cenarios: OK'

