#!/bin/bash

bdir=$HOME/gtdev/build_globaltickdata
idir=$HOME/gtapp
for d in bin lib64; do
	for f in $(ls $idir/$d); do
		if [ -f $bdir/$d/$f ]; then
			if [ $bdir/$d/$f -nt $idir/$d/$f ]; then
				echo WARNING: Newer instance of $f is available in $bdir. Try 'make install'. Aborting. No file has been copied.
				exit 1
			fi
		else
			echo WARNING: $f not found in $bdir/$d
		fi
	done
done

echo Copy to smrc-chi24:gtapp/ ...
rsync -auv $HOME/gtapp/ smrc-chi24:gtapp/
echo Copy to smrc-chi26:gtapp/ ...
rsync -auv $HOME/gtapp/ smrc-chi26:gtapp/
