#!/bin/sh
# Runs ci/check_subject.py and its tests inside the pinned Debian image of
# ci/subject.Dockerfile, as CI does, and records the image in the JSON.
# Needs Docker on x86-64. Usage: sh ci/check_in_debian.sh [functions.json]
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
out=${1:-functions.json}
image=$(sed -n 's/^FROM //p' "$root/ci/subject.Dockerfile" | head -n 1)
commit=${GITHUB_SHA:-$(git -C "$root" rev-parse HEAD)}

docker build --quiet --platform linux/amd64 --tag antman-subject-check \
    --file "$root/ci/subject.Dockerfile" "$root/ci" > /dev/null
docker run --rm --platform linux/amd64 --user "$(id -u):$(id -g)" \
    --volume "$root":/src --workdir /src \
    --env GITHUB_SHA="$commit" --env CHECK_IMAGE="$image" antman-subject-check \
    sh -c "python3 ci/check_subject.py '$out' && python3 -m unittest discover -s tests/ci"
