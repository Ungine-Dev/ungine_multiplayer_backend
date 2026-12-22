SSL_CMD=~/.acme.sh/acme.sh;
COMMAND="killall main";
WRK_DIR=../acme       ;
DMN_NME=spacesus.xyz  ;
CRT_DIR=./server.crt  ;
KEY_DIR=./server.key  ;
CHN_DIR=./server.chn  ;

( bash $SSL_CMD --issue -d $DMN_NME -w $WRK_DIR --cert-file $CRT_DIR --key-file $KEY_DIR --fullchain-file $CHN_DIR --reloadcmd $COMMAND )

exit

openssl ecparam -name prime256v1 -genkey -noout -out server.key
openssl req -new -key server.key -out server.csr
openssl x509 -req -days 365 -in server.csr -signkey server.key -out server.crt