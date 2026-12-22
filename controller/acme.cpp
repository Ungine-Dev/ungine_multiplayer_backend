#pragma once

/*────────────────────────────────────────────────────────────────────────────*/

namespace controller { void acme_server( uint port ){ try {

    auto app = express::http::add();

    app.USE( express::http::file( "./acme" ) );

    auto err = app.listen( "0.0.0.0", port, [=]( ssocket_t cli ){
        console::log( string::format( "[ACME] http://0.0.0.0:%d", port ) );
    }); if( !err.has_value() ){ throw err.error(); }

} catch( except_t err ){ 
    console::log  ( "[ACME]", err ); 
    process::delay(1000);
    process::exit (1); 
} }}

/*────────────────────────────────────────────────────────────────────────────*/