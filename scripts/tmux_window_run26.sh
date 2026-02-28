#!/bin/bash

function new_window {
	tmux new-window -n $1
	tmux split-window -v -t $1
	tmux split-window -h -t ${1}.1

	tmux send-keys -t ${1}.2 "ssh smrc-chi26 -t -- htop -u jelee" C-m
	tmux send-keys -t ${1}.3 'ssh smrc-chi26 -t -- "tmux ls; bash --login"' C-m
	tmux send-keys -t ${1}.1 "cd $HOME/hffit" C-m C-l

	tmux select-pane -t 3
}

name=run26
if tmux list-windows | grep -w $name > /dev/null 2>&1; then
	tmux select-window -t $name
else
	new_window $name
fi
