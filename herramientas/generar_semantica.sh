#!/bin/sh
set -eu
tsv="$1"
out="$2"
LC_ALL=C
export LC_ALL
awk -F'\t' '
NR==1{
  if($1!="tipo" || $2!="patron" || $3!="dominio" || $4!="intensidad" || $5!="rasgo" || $6!="efecto"){ print "cabecera TSV invalida" > "/dev/stderr"; exit 1 }
  next
}
NF!=6 { print "fila incompleta: " NR > "/dev/stderr"; exit 1 }
{
  pat=$2; dom=$3; inten=$4; rasgo=$5; ef=$6;
  if(pat in vistos){ print "patron duplicado: " pat " linea " NR > "/dev/stderr"; exit 1 }
  vistos[pat]=1
  if(pat !~ /^[a-z]+$/){ print "patron debe ser ascii minusculas: " pat " linea " NR > "/dev/stderr"; exit 1 }
  if(inten !~ /^-?[0-9]+$/){ print "intensidad invalida: " inten " linea " NR > "/dev/stderr"; exit 1 }
  if($1=="palabra" && (dom=="-" || dom=="_")){ print "palabra sin dominio: " NR > "/dev/stderr"; exit 1 }
  if(($1=="sufijo" || $1=="morfologia") && dom!="-" && dom!="_"){ print "sufijo/morfologia con dominio: " NR > "/dev/stderr"; exit 1 }
  d="0"
  if(dom=="agua") d="1";
  else if(dom=="fuego") d="2";
  else if(dom=="aire") d="3";
  else if(dom=="tierra") d="4";
  else if(dom=="luz") d="5";
  else if(dom=="sombra") d="6";
  else if(dom=="cuerpo") d="7";
  else if(dom=="emocion") d="8";
  else if(dom=="movimiento") d="9";
  else if(dom=="tiempo") d="10";
  else if(dom=="sonido") d="11";
  else if(dom=="forma") d="12";
  else if(dom=="vida") d="13";
  else if(dom=="muerte") d="14";
  else if(dom=="-" || dom=="_") d="0";
  else { print "dominio invalido: " dom " linea " NR > "/dev/stderr"; exit 1 }
  c="0"
  if(rasgo=="sustantivo") c="1";
  else if(rasgo=="verbo") c="2";
  else if(rasgo=="adjetivo") c="3";
  else if(rasgo=="adverbio") c="4";
  else if(rasgo=="otro") c="5";
  else if(rasgo=="gerundio") c="2";
  else if(rasgo=="participio") c="3";
  e="0"
  if(ef=="luz") e="1";
  else if(ef=="oscuro") e="2";
  else if(ef=="calma") e="3";
  else if(ef=="caos") e="4";
  else if(ef=="energia") e="5";
  else if(ef=="niebla") e="6";
  else if(ef=="acuarela") e="7";
  else if(ef=="tinta") e="8";
  else if(ef=="neon") e="9";
  else if(ef=="oleo") e="10";
  else if(ef=="deriva") e="11";
  else if(ef=="centro") e="12";
  else if(ef=="ciclo") e="13";
  else if(ef=="-") e="0";
  else { print "efecto invalido: " ef " linea " NR > "/dev/stderr"; exit 1 }
  print length(pat) "\t{\"" pat "\"," d "," inten "," c "," e "," (($1=="raiz")?1:0) "},"
}
' "$tsv" | sort -t'	' -k1,1rn -k2,2 | cut -f2- > "$out"