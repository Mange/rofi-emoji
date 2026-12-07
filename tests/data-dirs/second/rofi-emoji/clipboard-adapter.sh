#!/bin/sh
# Mock clipboard adapter for testing purposes.

case "$1" in
# Data is read from stdin and matches what we expect it to be.
verify)
  echo "Verifying"
  input="$(cat -)"
  if [ "$input" = "correct" ]; then
    echo "Verification succeeded"
    exit 0
  else
    echo "Verification failed"
    exit 1
  fi
  ;;
# Exit before reading stdin
die)
  echo "Dying"
  exit 1
  ;;
# Exit with specific exit code after reading stdin.
fail1)
  echo "Failing 1"
  cat -
  exit 1
  ;;
fail2)
  echo "Failing 2"
  cat -
  exit 2
  ;;
esac
