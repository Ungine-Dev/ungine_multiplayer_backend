#pragma once

/*────────────────────────────────────────────────────────────────────────────*/

namespace controller { void http_server( uint port ){ try {

    auto ssl = ssl_t( "./ssl/server.key", "./ssl/server.crt" );
    auto app = express::https::add( &ssl );

    app.USE([=]( express_https_t cli, function_t<void> next ){ do {
        
        cli.header( "Access-Control-Allow-Origin" , "*" );
    //  cli.header( "Content-Security-Policy"     , "*" );
        cli.header( "Cross-Origin-Embedder-Policy", "require-corp" );
        cli.header( "Access-Control-Allow-Headers", "Content-Type, Authorization" );
        
    } while(0); next(); });

    app.GET( "/payload", [=]( express_https_t cli ){

        auto usr = faker::generate( "${username}${@@@}" );
        auto uid = encoder::base64::atob(usr);

        uint prt = WSS__PORT; uint cpu = CPU__POOL;
        auto hst = GAME_HOST; auto port= WSS__PORT;
        auto rnd = faker::generate( "${@@@}" );

    cli.send_json( object_t({ { "endpoint", object_t({
        { "host" , hst }, { "port", prt }, 
        { "prot","wss" }, /*----------*/
    })},
        { "random" , rnd }, { "peer_name", usr }, 
        { "host_id", uid }, { "peer_id"  , uid }
    })); });

    //app.ALL([=]( express_https_t cli ){ cli.send( "not allowed" ); });
    app.USE( express::https::file( "./www" ) );

    auto err = app.listen( "0.0.0.0", port, [=]( ssocket_t cli ){
        console::log( string::format( "[HTTP] https://0.0.0.0:%d", port ) );
    }); if( !err.has_value() ){ throw err.error(); }

} catch( except_t err ){ 
    console::log  ( "[HTTP]", err ); 
    process::delay(1000);
    process::exit (1); 
} }}

/*────────────────────────────────────────────────────────────────────────────*/