#!/bin/bash

if tmux has-session -t my-session > /dev/null 2>&1; then
	echo tmux attaching to my-session
	tmux attach -d -t my-session

else
	echo tmux creating my-session
	tmux new-session -d -s my-session

	tmux rename-window -t my-session:1 V
	tmux split-window -h -t my-session:1
	tmux send-keys -t V.1 'cd ~' C-m C-l
	tmux send-keys -t V.2 'cd ~' C-m C-l

	tmux_window_build.sh
	tmux_window_code_browser.sh
	tmux_window_run24.sh
	tmux_window_run26.sh

	tmux select-window -t my-session:1
	tmux select-pane -t 1
	tmux -2 attach-session -t my-session
fi
