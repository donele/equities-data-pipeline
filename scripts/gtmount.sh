#!/bin/bash

if [[ $HOSTNAME == *"wron-mrct06"* ]]; then
	sshfs smrc-chi24:gtfit ~/gtfit
	sshfs smrc-chi24:gtrun ~/gtrun
	sshfs smrc-chi24:hffit ~/hffit
	sshfs smrc-chi26:hffit2 ~/hffit2
elif [[ $HOSTNAME == *"smrc-chi26"* ]]; then
	sshfs smrc-chi24:gtfit ~/gtfit
	sshfs smrc-chi24:gtrun ~/gtrun
	sshfs smrc-chi24:hffit ~/hffit
elif [[ $HOSTNAME == *"smrc-chi24"* ]]; then
	sshfs smrc-chi26:hffit2 ~/hffit2
fi
