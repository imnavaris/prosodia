#!/bin/sh
set -eu
tsv="$1"
out="$2"
awk -F'\t' 'NR==1{
  if($1!="tipo" || $2!="patron" || $3!="dominio" || $4!="intensidad" || $5!="rasgo"){ print "cabecera TSV invalida" > "/dev/stderr"; exit 1 }
  next
}
NF<5 { print "fila incompleta: " NR > "/dev/stderr"; exit 1 }
($1!="tipo") {
  pat=$2; dom=$3; inten=$4;
  gsub(/"/,"",pat);
  if(pat=="" || dom==""){ print "campo vacio: " NR > "/dev/stderr"; exit 1 }
  if(dom=="-" || dom=="_") next;
  d="0";
  if(dom=="agua") d="1";
  else if(dom=="fuego") d="2";
  else if(dom=="aire") d="3";
  else if(dom=="tierra") d="4";
  else if(dom=="luz") d="5";
  else if(dom=="sombra") d="6";
  else if(dom=="cuerpo") d="7";
  else if(dom=="emocion" || dom=="emoci\303\263n") d="8";
  else if(dom=="movimiento") d="9";
  else if(dom=="tiempo") d="10";
  else if(dom=="sonido") d="11";
  else if(dom=="forma") d="12";
  else if(dom=="vida") d="13";
  else if(dom=="muerte") d="14";
  else { print "dominio invalido: " dom " linea " NR > "/dev/stderr"; exit 1 }
  if(inten !~ /^-?[0-9]+$/){ print "intensidad invalida: " inten " linea " NR > "/dev/stderr"; exit 1 }
  print length(pat) "\t{\""pat"\","d","inten"},"
  next
}
# tipo desconocido: ignorar
' "$tsv" | sort -t'	' -k1,1rn -k2,2 | cut -f2- > "$out"
