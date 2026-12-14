entry start
.define SIZE 64
heap SIZE

.define MSG_ADDR msg
.define LOAD loadhr
.define SHOW printr

.define SHOW_TWICE(addr) \
	LOAD addr, r1 \
	SHOW r1 \
	SHOW r1

.define SKIP_HALT() \
	jmpl past@ \
	halt \
past@:

start:
	LOAD MSG_ADDR, r0
	SHOW r0
	SHOW_TWICE(msg)
	SKIP_HALT()
	SKIP_HALT()
	halt

.data
msg: .word "hi!\n"

greeting: .word x8 "Hello, World!\n"
