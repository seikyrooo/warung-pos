FROM alpine:3.21 AS build
RUN apk add --no-cache gcc musl-dev
WORKDIR /src
COPY main.c .
RUN gcc -std=c11 -O2 -Wall -Wextra -static -o warung-pos main.c

FROM scratch
COPY --from=build /src/warung-pos /
USER 65534
ENTRYPOINT ["/warung-pos"]
