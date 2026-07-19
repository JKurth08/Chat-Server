# Chat-Server
This is a simple chat server I wrote in C. It implements my very own arena allocator. It's not perfect and wasn't intended to be. I came across this article and built this project alongside reading it to learn more about TCP and networking. 
https://blog.netherlabs.nl/articles/2009/01/18/the-ultimate-so_linger-page-or-why-is-my-tcp-not-reliable

Note: The server and client source is designed to compile c99 but the _Static_assert in arena.c is strictly c11. I will probably change this later and make the arena code c89 compataible as well. 

## Compile
```make all```

## Clean
```make clean```

## Compile with debug
```make debug```

## Start server
```./server```

## Connect to server
```./client <name>```
