#!/bin/bash

function new_window {
	tmux new-window -n $1 -c "$HOME/gtfit"
	tmux split-window -h -p 35 -t ${1}.1 -c "$HOME/gtdev/build_globaltickdata_debug"
	tmux split-window -v -p 60 -t ${1}.2 -c "$HOME/gtdev/globaltickdata/source"
	tmux split-window -v -t ${1}.2 -c "$HOME/gtdev/build_globaltickdata"

	tmux select-window -t $1
	tmux select-pane -t 2
}

name=build
if tmux list-windows | grep -w $name > /dev/null 2>&1; then
	tmux select-window -t $name
else
	new_window $name
fi
