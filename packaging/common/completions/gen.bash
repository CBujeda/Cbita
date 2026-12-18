# Autocompletado Bash para gen (cbita-gen / Cbita)

_cbita_gen_complete() {
    local app="${COMP_WORDS[0]}"
    local cur="${COMP_WORDS[COMP_CWORD]}"
    local raw line
    local want_files=0
    local candidates=()
    raw=$("$app" --__complete "$COMP_CWORD" "${COMP_WORDS[@]}" 2>/dev/null)
    while IFS= read -r line; do
        if [ "$line" = "__CBITA_FILES__" ]; then
            want_files=1
        elif [ -n "$line" ]; then
            candidates+=("$line")
        fi
    done <<< "$raw"
    COMPREPLY=()
    if [ ${#candidates[@]} -gt 0 ]; then
        COMPREPLY=( $(compgen -W "${candidates[*]}" -- "$cur") )
    fi
    if [ "$want_files" -eq 1 ]; then
        COMPREPLY+=( $(compgen -f -- "$cur") )
    fi
}

complete -o default -F _cbita_gen_complete gen
