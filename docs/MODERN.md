# dfbhd.exe: notes for the modern build

This file records retail behaviour that is not a bug, but that the modern
build of the game must examine. Each item gives what the retail code does
and the address of the function. The modern build can keep, change or
remove the behaviour; record the decision here.

## To review for the modern build

* The server always gives a slot to one address (`netsock.cpp`,
  `netsock_HandleJoin` 0x5befe0 and `netsock_ReuseConn` 0x5bef00): when
  the server is full, a join request from the address 65.211.238.x with
  the port 0xdead gets the slot 1, and the client that had the slot 1 is
  disconnected.
