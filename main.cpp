#define NODEPP_EVENT_SCHEDULER NODEPP_SCHEDULER_IOURING
#define NODEPP_ALLOW_THROW_EXCEPTION 0
#define NODEPP_ALLOW_ALLOCATOR 0

/*────────────────────────────────────────────────────────────────────────────*/

#define HTTP_PORT string::to_uint( process::env::get( "HTTP_PORT" ) )
#define ACME_PORT string::to_uint( process::env::get( "ACME_PORT" ) )
#define WSS__PORT string::to_uint( process::env::get( "WSS__PORT" ) )
#define CPU__POOL string::to_uint( process::env::get( "CPU__POOL" ) )
#define CPU_ID    string::to_uint( process::env::get( "CPU"       ) )
#define GAME_FRME                  process::env::get( "GAME_FRME" )
#define GAME_HOST regex::match( cli.headers["Host"], "[^:]+" ); // process::env::get( "GAME_HOST" )

/*────────────────────────────────────────────────────────────────────────────*/

#include <nodepp/nodepp.h>

/*────────────────────────────────────────────────────────────────────────────*/

#include <nodepp/os.h>
#include <nodepp/wss.h>
#include <nodepp/timer.h>
#include <nodepp/tuple.h>
#include <nodepp/optional.h>

/*────────────────────────────────────────────────────────────────────────────*/

#include <express/https.h>
#include <express/http.h>
#include <apify/apify.h>
#include <faker/faker.h>

/*────────────────────────────────────────────────────────────────────────────*/

using namespace nodepp;

/*────────────────────────────────────────────────────────────────────────────*/

#include "controller/acme.cpp"
#include "controller/http.cpp"
#include "controller/ws.cpp"

/*────────────────────────────────────────────────────────────────────────────*/

void server(){
     controller::ws_server  ( WSS__PORT );
     controller::http_server( HTTP_PORT );
}

/*────────────────────────────────────────────────────────────────────────────*/

void onMain(){ 
    
    os::set_process_priority( os::PRIORITY::HIGH_PRIORITY );
    process::env::init( ".env" );

    os::set_hard_fileno( (uint)-1 );
    os::set_soft_fileno( (uint)-1 ); server();

}

/*────────────────────────────────────────────────────────────────────────────*/