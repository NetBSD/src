# $NetBSD: t_regex.sh,v 1.4 2026/12/17 01:39:27 riastradh Exp $
#
# Copyright (c) 2008 The NetBSD Foundation, Inc.
# All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
# 1. Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
# 2. Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the distribution.
#
# THIS SOFTWARE IS PROVIDED BY THE NETBSD FOUNDATION, INC. AND CONTRIBUTORS
# ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
# TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
# PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS
# BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
# CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
# SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
# INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
# CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
# ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
# POSSIBILITY OF SUCH DAMAGE.
#

check()
{
	local dataname="${1}"; shift

	prog="$(atf_get_srcdir)/h_regex"
	data="$(atf_get_srcdir)/data/${dataname}.in"

	case $dataname in
	backref)
		atf_expect_fail "PR lib/61152: regexec buffer overread"
		;;
	esac

	atf_check -x "${prog} <${data}"
	atf_check -x "${prog} -el <${data}"
	atf_check -x "${prog} -er <${data}"
}

cleanup()
{

	if [ -f h_regex.core ]; then
		gdb -batch -ex bt "$(atf_get_srcdir)"/h_regex h_regex.core
	fi
}

create_tc()
{
	local name="${1}"; shift
	local descr="${1}"; shift

	atf_test_case "${name}" cleanup
	eval "${name}_head() { atf_set 'descr' '${descr}'; }"
	eval "${name}_body() { check '${name}'; }"
	eval "${name}_cleanup() { cleanup '${name}'; }"

	atf_add_test_case "${name}"
}

multiback_data() {
    cat << \_EOF 
'\\B(a|b)[ab]' 20c3836262 1 case,rc=0 rm_so=3 rm_eo=5 (string is 5 bytes)
'\\B(a|b)[ab]' 20c3836262 1 icase,rc=0 rm_so=3 rm_eo=5 (string is 5 bytes)
'\\B[ab]' 20c3836262 1 case,rc=0 rm_so=3 rm_eo=4 (string is 5 bytes)
'\\B(a|b)b' 20c3836262 1 case edge,rc=0 rm_so=3 rm_eo=5 (string is 5 bytes)
'(a|b)[ab]' 20c3836262 1 case,rc=0 rm_so=3 rm_eo=5 (string is 5 bytes)
'\\B(a|b)b' 20626262 1 case,rc=0 rm_so=2 rm_eo=4 (string is 4 bytes)
'\\B[ab]' 0920c3836262206261 1 case edge,rc=0 rm_so=4 rm_eo=5 (string is 9 bytes)
_EOF
}

atf_test_case multiback
multiback_head()
{
	atf_set "descr" "Check that moving to the previous multibyte char works"
}

multiback_body()
{
	# for PR/61017
	OIFS="$IFS"
	IFS=","
	prog="$(atf_get_srcdir)/h_match"
	multiback_data | while read a b; do
		eval atf_check -o inline:'"$b"\\n' ${prog} $a
	done
	IFS="$OIFS"
}

atf_init_test_cases()
{
	create_tc basic "Checks basic functionality"
	create_tc paren "Checks parentheses"
	create_tc anchor "Checks anchors and REG_NEWLINE"
	create_tc error "Checks syntax errors and non-errors"
	create_tc meta "Checks metacharacters and backslashes"
	create_tc backref "Checks back references"
	create_tc repet_ordinary "Checks ordinary repetitions"
	create_tc repet_bounded "Checks bounded repetitions"
	create_tc repet_multi "Checks multiple repetitions"
	create_tc bracket "Checks brackets"
	create_tc complex "Checks various complex examples"
	create_tc subtle "Checks various subtle examples"
	create_tc c_comments "Checks matching C comments"
	create_tc subexp "Checks subexpressions"
	create_tc startend "Checks STARTEND option"
	create_tc nospec "Checks NOSPEC option"
	create_tc zero "Checks NULs"
	create_tc word_bound "Checks word boundaries"
	create_tc regress "Checks various past problems and suspected problems"

	atf_add_test_case multiback
}
