#!/bin/bash
function ts {
  args=$@
  tmux send-keys -t right "$args" C-m
}
function ts0 {
  args=$@
  tmux send-keys -t 0 "$args" C-m
}
function ts1 {
  args=$@
  tmux send-keys -t 1 "$args" C-m
}
function ts2 {
  args=$@
  tmux send-keys -t 2 "$args" C-m
}
function ts3 {
  args=$@
  tmux send-keys -t 3 "$args" C-m
}
function ts4 {
  args=$@
  tmux send-keys -t 4 "$args" C-m
}
function ts5 {
  args=$@
  tmux send-keys -t 5 "$args" C-m
}
function ts6 {
  args=$@
  tmux send-keys -t 6 "$args" C-m
}
function ts7 {
  args=$@
  tmux send-keys -t 7 "$args" C-m
}
function ts8 {
  args=$@
  tmux send-keys -t 8 "$args" C-m
}

# tail -f of the most recent file in the directory.
function ltf {
last_file=`ls -rt *.log *.txt 2> /dev/null | tail -n 1`
echo $ tail -f $last_file
tail -f $last_file
}

# Get the list of the log files of the running mx.exe's.
function lmx {
for pid in `ps -e | grep mx | grep -v lmx | awk '{print $1}'`
do
	ls -l /proc/$pid/fd | grep ' 1 ->' | awk "{print $pid,\$NF}"
done
}

# anaoos file
# ao <ntrees> <file>
function ao {
awk "{if((\$1==\"t\"||\$1==\"w\")&&\$2==$1) print \$0}" $2
}
# oos <file>
function oos {
for ifile in $@
do
	echo $ifile
done
for ifile in $@
do
	ntrees=`awk '{if($2!="nTree"&&max<$2) max=$2}; END {print max}' $ifile`
	awk "{if((\$1==\"t\"||\$1==\"w\")&&\$2==$ntrees) print \$0}" $ifile
done
}

