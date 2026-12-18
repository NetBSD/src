#	$NetBSD: Makefile,v 1.16 2026/12/18 06:06:47 thorpej Exp $

#
# Use this file to regenerate DRACO, GENERIC, INSTALL
# out of the GENERIC.in template.
#

all: DRACO GENERIC INSTALL

DRACO: __generate_config

GENERIC: __generate_config

INSTALL: __generate_config

__generate_config: .USE GENERIC.in Makefile
	@echo Generating ${.TARGET}...
	@printf '# '$$ > ${.TARGET}
	@echo NetBSD$$ >> ${.TARGET}
	@echo '#' >> ${.TARGET}
	@echo '# This file was automatically created.' >> ${.TARGET}
	@echo '# Changes will be lost when make is run in this directory.' >> ${.TARGET}
	@echo '#' >> ${.TARGET}
	@printf '# Created from: ' >> ${.TARGET}
	${TOOL_SED} -e '1s/$$NetBSD/NetBSD/' GENERIC.in |\
		m4 -P -DM4_Target=${.TARGET} >> ${.TARGET}

.include <bsd.own.mk>
