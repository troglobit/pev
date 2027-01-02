#!/bin/sh
# Run the tests given as arguments and report in TAP, the Test Anything
# Protocol.  Exit status of a test: 0 pass, 77 skip, anything else fail.
# A test that hangs is a failed test.  It is killed, since a pev program
# stuck in the event loop may not react to SIGTERM.  That takes timeout,
# or gtimeout from Homebrew coreutils.
#
# What a test prints is passed on as it comes, as TAP comments ahead of
# the result line for that test.

tmo=${TIMEOUT:-30}
failed=0
num=0
run=

for cmd in timeout gtimeout; do
	if command -v "$cmd" >/dev/null 2>&1; then
		run="$cmd -s KILL $tmo"
		break
	fi
done
[ -n "$run" ] || echo "# neither timeout nor gtimeout found, a test that hangs is not killed"

echo "1..$#"

for t in "$@"; do
	num=$((num + 1))

	# The exit status takes fd 3 past sed, which has the test's output
	{ rc=$({
		(exec 2>&1; $run "./$t"; echo $? >&3) \
			| sed 's/^/# /' >&4
	} 3>&1); } 4>&1

	case $rc in
		0)
			echo "ok $num - $t"
			;;
		77)
			echo "ok $num # skip $t"
			;;
		*)
			echo "# exit status $rc"
			echo "not ok $num - $t"
			failed=$((failed + 1))
			;;
	esac
done

[ "$failed" -eq 0 ]
