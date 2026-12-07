#!/usr/bin/env sh

# Before running the script make sure a lumshot daemon with a matching version
# is running

# The first argument to this script is a path to the lumshot executable
[ -n "$1" ] && lumshot="$1" || lumshot='lumshot'

# TODO Before proper stderr logging is implemented, you will have to look at the
# system notifications

rm -rf /tmp/lumshot_path_test 2>/dev/null
mkdir -p /tmp/lumshot_path_test
cd /tmp/lumshot_path_test

echo ">> Nonexistent directory. This command should give an invalid path error."
"$lumshot" screen -p blah/blah

sleep 2
echo ">> The output file is specified relative to PWD"
"$lumshot" screen -p relative.png

sleep 2
echo ">> Absolute paths work too"
"$lumshot" screen -p /tmp/lumshot_path_test/absolute.png

sleep 2
mkdir subdir
echo ">> Redundancy in the path will be removed"
"$lumshot" screen -p /tmp/lumshot_path_test/subdir/..///redundancy_removed.png

sleep 2
echo ">> If the destination is a directory, the file name is generated from strf from the config"
"$lumshot" screen -p ./

sleep 2
echo ">> If the output file has no suffix, it will be added (png)"
"$lumshot" screen -p /tmp/lumshot_path_test/without_suffix

sleep 2
echo ">> Other suffixes are supported, and the image format will match it"
"$lumshot" screen -p /tmp/lumshot_path_test/jpg_suffix.jpg

sleep 2
echo ">> If the destination path exists, it will have _NUM appended to the base name"
"$lumshot" screen -p /tmp/lumshot_path_test/absolute.png

sleep 2
echo ">> Same thing again but without specifying a suffix"
"$lumshot" screen -p /tmp/lumshot_path_test/absolute

sleep 2
