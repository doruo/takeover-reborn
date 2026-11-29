#!/usr/bin/env bash
# fetch_third_parties.sh - the libraries the game uses all come with Kiln,
# which fetches its own.
exec bash "$(dirname "$0")/../kiln/tools/fetch_third_parties.sh"
