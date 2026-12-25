# addt.sh "title" file : prepend to TEMPLATE.md after its header
{ head -1 TEMPLATE.md; echo; echo "## $1"; echo '```'; cat $2; echo '```'; tail -n +2 TEMPLATE.md; } > T.new && mv T.new TEMPLATE.md
