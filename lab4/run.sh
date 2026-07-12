#!/bin/bash

docker run --rm -it \
  -h xv6 \
  -u $(id -u):$(id -g) \
  -v /etc/passwd:/etc/passwd:ro \
  -v /etc/group:/etc/group:ro \
  -v $(pwd)/xv6-riscv:/xv6 \
  cs236/xv6:latest
