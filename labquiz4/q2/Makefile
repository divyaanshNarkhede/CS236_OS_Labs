PARTS := p2a p2b p2c p2d

all: $(PARTS)

%: %.c
	gcc -o $@ rwlock.c $< -lpthread

clean: 
	rm -f $(PARTS)
