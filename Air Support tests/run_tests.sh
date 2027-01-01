#!/bin/bash
# Tests the mission "Air Support all objectives" in single player, without a window and without network.
# Needs "Arma Reforger Server" from Steam. The mod itself is not changed, the tests run on a copy in the temp folder.
#
# Usage (Git Bash):  ./run_tests.sh            all tests, about 20 minutes
#                    ./run_tests.sh Ending:C   only this one
# Names are group:crash site of the pilots. MAX=2 ./run_tests.sh runs 2 at a time instead of 4 (each needs 2.5 GB of memory).
HERE="$(cd "$(dirname "$0")" && pwd -W)"
MOD="${MOD:-$HERE/../Air Support all objectives}"
OUT="${OUT:-$(cygpath -m "${TEMP:-/tmp}")/asao_tests}"
SERVER="${SERVER:-/e/SteamLibrary/steamapps/common/Arma Reforger Server}"
WORLD="worlds/SP/SP02/SP02_AirSupportAllObjectives.ent"
[ $# = 0 ] && set -- Convoy:C Damage:A Damage:B Damage:C Damage:D Damage:E EmptyBtr:C Ending:C LostTeams:C Boarding:A Boarding:B Boarding:C Brdm:C FriendlyFire:A FriendlyFire:B FriendlyFire:C FullPilots:A FullPilots:B FullPilots:C FullTeam:A FullTeam:B FullTeam:C Gunners:C HardLanding:C Lancre:C Map:C Montignac:A Montignac:C Regina:C Retreat:A Retreat:B Retreat:C SmallTalk:C Supplies:A Supplies:C Vehicles:C

# removes what an earlier run left in the temp folder
for old in addons/asao results; do
  [ -d "$OUT/$old" ] && rm -r "${OUT:?}/$old"
done
mkdir -p "$OUT/addons/asao" "$OUT/results"
for x in Missions Missions.meta Scripts addon.gproj resourceDatabase.rdb worlds worlds.meta; do
  cp -r "$MOD/$x" "$OUT/addons/asao/" || exit 1
done
for old in "$OUT/addons/asao/Scripts/Game/ASAO/"ASAO_TEST_*.c; do
  [ -f "$old" ] && rm "$old"
done
cp "$HERE"/tests/*.c "$OUT/addons/asao/Scripts/Game/ASAO/"

cd "$SERVER" || exit 1
export MSYS2_ARG_CONV_EXCL='*'
run() {
  local name="$1-$2" dir code
  [ -d "$OUT/profiles/$name" ] && rm -r "${OUT:?}/profiles/${name:?}"
  mkdir -p "$OUT/profiles/$name"
  timeout "${LIMIT:-600}" nice -n 10 ./ArmaReforgerServerDiag.exe -world "$WORLD" -addonsDir "$OUT/addons" -addons 68ACA5A1FADB564E \
    -profile "$OUT/profiles/$name" -noBackend -noThrow -disableCrashReport -nosound -maxFPS 60 -autotest "ASAO_$1Suite" -asaoSite "$2" > /dev/null 2>&1
  code=$?
  dir=$(ls -td "$OUT/profiles/$name/logs/"*/ | head -1)
  cp "$dir/console.log" "$OUT/results/$name.log"
  [ -f "$dir/junit.xml" ] && cp "$dir/junit.xml" "$OUT/results/$name.xml"
  echo "$code" > "$OUT/results/$name.exit"
}
for t in "$@"; do
  while [ "$(jobs -rp | wc -l)" -ge "${MAX:-4}" ]; do wait -n; done
  run "${t%%:*}" "${t##*:}" &
  sleep 2
done
wait

bad=0
for t in "$@"; do
  name="${t%%:*}-${t##*:}"
  xml="$OUT/results/$name.xml"
  if [ ! -f "$xml" ]; then
    echo "BROKEN  $name (no report, exit code $(cat "$OUT/results/$name.exit"))"
    grep -aE "SCRIPT +\(E\).*ASAO_" "$OUT/results/$name.log" | head -5 | cut -c1-220
    bad=1
  elif grep -qE '<(failure|error)' "$xml"; then
    echo "FAILED  $name"
    grep -oE '<(failure|error)[^>]*>[^<]*' "$xml" | cut -c1-250
    bad=1
  else
    echo "passed  $name ($(grep -c '<testcase' "$xml") tests)"
  fi
done
echo "Logs: $OUT/results"
exit $bad
