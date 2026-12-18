# Autocompletado Fish para gen (cbita-gen / Cbita)

function __cbita_gen_complete
    set -l tokens (commandline -opc)
    set -l current (commandline -ct)
    set -l app $tokens[1]
    set -l cword (count $tokens)
    for line in ($app --__complete $cword $tokens $current 2>/dev/null)
        if test "$line" != "__CBITA_FILES__"
            echo $line
        end
    end
end

complete -c gen -f -a '(__cbita_gen_complete)'
