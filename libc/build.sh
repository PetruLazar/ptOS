#!/bin/bash

status=0

compileall src obj "-I include -masm=intel -mcmodel=kernel" || status=1

if [ $status -eq 0 ]; then
	echo "Finished"
else
	echo "Failed to compile libc"
fi

exit $status