CFLAGS	= -I/usr/X11R6/include -DX11 -Wall
LDLIBS	= -L/usr/X11R6/lib -lglut -lGLU -lGL -lm
OBJECTS	= $(patsubst %.c,%.o,$(wildcard *.c))
TARGET	= cgsample12

.PHONY: clean depend

$(TARGET): $(OBJECTS)
	$(LINK.c) $^ $(LOADLIBES) $(LDLIBS) -o $@

clean:
	-$(RM) $(TARGET) *.o *~ .*~ core

depend:
	$(CC) $(CFLAGS) -MM *.c > $(TARGET).dep

-include $(wildcard *.dep)
