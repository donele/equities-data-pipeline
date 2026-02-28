#!/bin/bash

# Copies the scripts to the local copy of the repository where the changes can be committed.

if [[ $HOSTNAME == *"wron-mrct06"* ]]; then
	dest=$HOME/gtdev/globaltickdata/scripts
	rsync -lptgouv ~/.bash_profile ~/.bashrc ~/.vimrc ~/.tmux.conf ~/.cgdb/cgdbrc ~/.elinks/elinks.conf ~/.gitconfig $dest
fi
