BEGIN {
	s = 0
}
/<pre>/ {
	s = 1
}
/<\/pre>/ {
	s = 0
}
{
	if (s == 1) {
		s = 2
	} else if (s == 2) {
		gsub("&", "\\&A;")
		gsub("<", "\\&L;")
		gsub(">", "\\&G;")
		gsub("([0-9]+\\.?|[0-9]*\\.?[0-9]+)(([eE][0-9]+)?|n)|0[xX][0-9a-fA-F]+|\"([^\\\\\"]|\\.)*\"|'([^\\\\']|\\.)*'|`([^\\\\`]|\\.)*`|([a-zA-Z_][a-zA-Z0-9_]+)", "<i>&</i>")
		gsub("<i>([a-zA-Z_][a-zA-Z0-9_]+)</i>", "<u>&</u>")
		gsub("<u><i>", "<u>"); gsub("</i></u>", "</u>")
		gsub("<u>for</u>", "<b>&</b>")
		gsub("<b><u>", "<b>"); gsub("</u></b>", "</b>")
		gsub("<i>`([A-Z_]{4,})`</i>|<u>([A-Z_]{4,})</u>", "<var>&</var>")
		gsub("<var><i>`", "<i>`<var>"); gsub("`</i></var>", "</var>`</i>")
		gsub("<var><u>", "<i><var>"); gsub("</u></var>", "</var></i>")
		gsub("&A;", "\\&amp;")
		gsub("&L;", "\\&lt;")
		gsub("&G;", "\\&gt;")
	}
	print
}
