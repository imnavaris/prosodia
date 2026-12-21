#!/bin/sh
set -eu
tsv="$1"
out="$2"
awk -F'\t' 'NR==1{next} NF>=4 && ($1=="palabra" || $1=="raiz") {
  pat=$2; dom=$3; inten=$4;
  gsub(/"/,"",pat);
  if(pat=="" || dom=="") next;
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
  else { print "dominio invalido: " dom > "/dev/stderr"; exit 1 }
  if(inten+0 < 0) inten=0;
  print length(pat) "\t{\""pat"\","d","inten"},"
}' "$tsv" | sort -t'	' -k1,1rn -k2,2 | cut -f2- > "$out"
