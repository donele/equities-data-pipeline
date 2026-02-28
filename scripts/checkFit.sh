#!/bin/bash
function do_event {
[[ "$1" == "US" || "$1" == "UF" || "$1" == "CA" || "$1" == "EU" ]]
}

# Working directory.
dir=$HOME/hffit2
cd $dir || {
echo "Cannot change to $dir" >&2
exit 1
}

for m in `ls -d ??`; do
	echo
	echo -n "$m "

	echo -n "om"
	for f in `ls $m/fit/restar60\;0/coef`; do
		echo -n " ${f:4:8}"
	done
	echo

	echo -n "   tm"
	for f in `ls $m/fit/tar600\;60_1.0_tar3600\;660_0.5/coef`; do
		echo -n " ${f:4:8}"
	done
	echo

	if do_event $m; then
		echo -n "  ome"
		for f in `ls $m/fitTevt/restar60\;0/coef`; do
			echo -n " ${f:4:8}"
		done
		echo
	fi
done
