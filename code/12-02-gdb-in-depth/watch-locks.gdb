break take if $_streq(name, "lock")
commands
  silent
  printf "take %d of %d locks\n", count, shelf[4].pieces
  continue
end
run
