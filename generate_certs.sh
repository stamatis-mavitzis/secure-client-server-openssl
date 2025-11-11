#!/bin/bash
# -----------------------------------------------------------------------------
# Certificate Generation Script for Mutual TLS Assignment (SAFE VERSION)
# -----------------------------------------------------------------------------
# This script generates:
#   - Root CA certificate and key
#   - Server certificate and key (signed by CA)
#   - Client certificate and key (signed by CA)
#   - Optional rogue CA and rogue client (for testing)
# -----------------------------------------------------------------------------
set -e

CERT_DIR="certs"
mkdir -p "$CERT_DIR"
cd "$CERT_DIR"

echo "Cleaning old certificates (only .crt/.key/.csr/.srl)..."
rm -f ca.* server.* client.* rogue_ca.* rclient.* *.srl *.csr

# -----------------------------------------------------------------------------
# 1 Create Root Certificate Authority (CA)
# -----------------------------------------------------------------------------
echo "Generating Root CA..."
openssl req -x509 -nodes -days 365 -newkey rsa:2048 \
  -keyout ca.key -out ca.crt \
  -subj "/C=GR/ST=Crete/L=Chania/O=TechnicalUniversityofCrete/OU=ECE Lab/CN=RootCA"

# -----------------------------------------------------------------------------
# 2 Generate Server Certificate (signed by CA)
# -----------------------------------------------------------------------------
echo "Generating Server key and CSR..."
openssl req -new -newkey rsa:2048 -nodes -keyout server.key \
  -out server.csr \
  -subj "/C=GR/ST=Crete/L=Chania/O=TechnicalUniversityofCrete/OU=ECE Lab/CN=localhost"

echo "Signing Server certificate with Root CA..."
openssl x509 -req -in server.csr -CA ca.crt -CAkey ca.key \
  -CAcreateserial -out server.crt -days 365 -sha256

# -----------------------------------------------------------------------------
# 3 Generate Client Certificate (signed by same CA)
# -----------------------------------------------------------------------------
echo "Generating Client key and CSR..."
openssl req -new -newkey rsa:2048 -nodes -keyout client.key \
  -out client.csr \
  -subj "/C=GR/ST=Crete/L=Chania/O=TechnicalUniversityofCrete/OU=ECE Lab/CN=client"

echo "Signing Client certificate with Root CA..."
openssl x509 -req -in client.csr -CA ca.crt -CAkey ca.key \
  -CAcreateserial -out client.crt -days 365 -sha256

# -----------------------------------------------------------------------------
# 4 Optional: Rogue CA and Client (for testing rclient)
# -----------------------------------------------------------------------------
echo "Generating Rogue CA and Client (for rclient testing)..."
openssl req -x509 -nodes -days 365 -newkey rsa:2048 \
  -keyout rogue_ca.key -out rogue_ca.crt \
  -subj "/C=GR/ST=Crete/L=Chania/O=FakeOrg/OU=HackerLab/CN=FakeCA"

openssl req -new -newkey rsa:2048 -nodes -keyout rclient.key -out rclient.csr \
  -subj "/C=GR/ST=Crete/L=Chania/O=FakeOrg/OU=HackerLab/CN=rogueclient"

openssl x509 -req -in rclient.csr -CA rogue_ca.crt -CAkey rogue_ca.key \
  -CAcreateserial -out rclient.crt -days 365 -sha256

# -----------------------------------------------------------------------------
# 5 Verification
# -----------------------------------------------------------------------------
echo "Verifying certificates..."
openssl verify -CAfile ca.crt server.crt || true
openssl verify -CAfile ca.crt client.crt || true
openssl verify -CAfile rogue_ca.crt rclient.crt || true

echo "All certificates successfully generated inside: $CERT_DIR"
