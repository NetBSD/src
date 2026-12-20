# $NetBSD: varmod-scope.mk,v 1.1 2026/12/20 16:22:54 sjg Exp $
#
# Tests for :scope=
#

all: one two

# expect+1: all src = one two
.info all src = ${.ALLSRC:scope=all}

one two:
	@echo $@: src=${>:scope=$@}
	@echo -e "\tall src = ${.ALLSRC:scope=all}"

all: five
two: one
three:
	@echo $@: oops=${.ALLSRC:scope=missing}

VAR = this is global scope

five: three
five: VAR = this is target local scope
	@echo $@:
	@echo -e "\tlocal  VAR=${VAR}"
	@echo -e "\tglobal VAR=${VAR:scope=global}"

# expect+1: all src = one two five
.info all src = ${.ALLSRC:scope=all}

