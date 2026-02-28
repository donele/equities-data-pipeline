#!/bin/bash

# Globaltickdata
ctags -R -f /home/jelee/gtdev/tags /home/jelee/gtdev/globaltickdata/source

# Optionlibs
ctags -R -f /home/jelee/.vim/optionlibs.tags /usr/src/debug/optionlibs-1.1

# Boost
rpm -ql boost-devel | grep -E -o '/usr/include/.*\.(h|hpp)' | grep -v 'usr/include/boost/typeof/' | grep -v 'usr/include/boost/phoenix/' | grep -v 'usr/include/boost/fusion' > ~/.vim/boost-filelist
ctags --sort=foldcase --c++-kinds=+p --fields=+iaS --extra=+q -f ~/.vim/boost.tags -L ~/.vim/boost-filelist

# Cscope
cd $HOME/gtdev
find globaltickdata/source -name '*.cpp' -o -name '*.h' > cscope.files
cscope -q -R -b -i cscope.files

