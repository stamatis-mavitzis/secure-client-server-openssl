# Assignment 1 — Mutual TLS server/client (OpenSSL)

## Files included
- server.c         — TLS 1.2 server requiring client certificates (mutual TLS)
- client.c         — TLS 1.2 client presenting client.crt and client.key
- rclient.c        — Rogue client (signed by different CA) to test rejection
- generate_certs.sh — script to create CA, server and client certs
- Makefile

## How to generate certificates
Run:
```bash
chmod +x generate_certs.sh
./generate_certs.sh
```
This creates:
```
ca.key ca.crt
server.key server.csr server.crt
client.key client.csr client.crt
```
To create a rogue CA and rogue client cert (script hints provided in generate_certs.sh or add manually):
```bash
# rogue CA
openssl req -x509 -nodes -days 365 -newkey rsa:2048   -keyout rogue_ca.key -out rogue_ca.crt   -subj "/C=GR/ST=Crete/L=Chania/O=FakeOrg/OU=HackerLab/CN=FakeCA"

# rogue client
openssl req -new -newkey rsa:2048 -nodes -keyout rclient.key   -out rclient.csr -subj "/C=GR/ST=Crete/L=Chania/O=FakeOrg/OU=HackerLab/CN=rogueclient"
openssl x509 -req -in rclient.csr -CA rogue_ca.crt -CAkey rogue_ca.key   -CAcreateserial -out rclient.crt -days 365 -sha256
```

## Dependencies 
```bash
sudo apt update​
sudo apt install openssl libssl-dev
```


## Compilation
You can use the Makefile:
```bash
make certs       # runs generate_certs.sh (if executable)
make             # builds server client rclient
```
Or compile directly:
```bash
gcc -Wall -o server server.c -lssl -lcrypto
gcc -Wall -o client client.c -lssl -lcrypto
gcc -Wall -o rclient rclient.c -lssl -lcrypto
```

## Run
1. Start server (example port 8082):
```bash
./server 8082
```
2. In another terminal run the client:
```bash
./client 127.0.0.1 8082
```
You should see the client send the XML and server reply with the hardcoded XML response.

3. Rogue client demonstration:
```bash
# ensure rclient.crt / rclient.key exist and are signed by a different CA
./rclient 127.0.0.1 8082
```
Server should print `peer did not return a certificate or returned an invalid one` or similar verification error.

## Notes (parameters explained)
- `openssl req -x509 -nodes -days 365 -newkey rsa:2048 -keyout ca.key -out ca.crt -subj "..."`  
  Creates a self-signed CA certificate (`ca.crt`) and private key (`ca.key`) valid 365 days using RSA 2048.
- `openssl req -new -newkey rsa:2048 -nodes -keyout server.key -out server.csr -subj "..."`  
  Creates server private key and CSR (certificate signing request).
- `openssl x509 -req -in server.csr -CA ca.crt -CAkey ca.key -CAcreateserial -out server.crt -days 365 -sha256`  
  Signs server CSR with CA to generate server.crt.

## Troubleshooting
- If you get `certificate verify failed` from client: ensure `ca.crt` is present and was the CA used to sign `server.crt`.
- If server prints `peer did not return a certificate or returned an invalid one` it means:
  - client did not present a certificate or
  - the presented certificate failed verification (not signed by the CA in `ca.crt`).
- To debug TLS handshake details use `openssl s_client -connect 127.0.0.1:8082 -CAfile ca.crt`.
