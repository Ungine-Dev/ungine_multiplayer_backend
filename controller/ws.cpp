#pragma once
#define SECRET "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz"

/*────────────────────────────────────────────────────────────────────────────*/

namespace controller { struct room_t {
    object_t data; string_t room; wss_t peer;
    invoker_t<int,string_t> invk;
    uchar_64 stmp; ulong size;
}; }

namespace controller { map_t<string_t,map_t<string_t,ptr_t<room_t>>> que; }

/*────────────────────────────────────────────────────────────────────────────*/

namespace controller {

    optional_t<ptr_t<room_t>> room_to_id( string_t room ){ do {

        if( room.empty(   ) ){ break; }
        if( room.size()!=10 ){ break; }

        auto reg=room.slice_view(0,2); if( !que.has(reg) ){ break; }
        auto rid=room.slice_view( 2 ); auto raw=que[reg];
        /*--------------------------*/ if( !raw.has(rid) ){ break; }
    
    return raw[rid]; } while(0); return nullptr; }
    
    string_t id_to_room( string_t reg, string_t rid ) {
    return string::join( "", reg, rid ); }

    string_t room_to_string( ptr_t<room_t> item ){
    array_t<object_t> out;

        for( auto x: item ){ out.push( object_t({
           { "data", item->data },
           { "room", item->room },
           { "stmp", item->stmp },
           { "size", item->size }, 
        }) );}

    return json::stringify( out ); }

}

/*────────────────────────────────────────────────────────────────────────────*/

namespace controller { 

    promise_t<ptr_t<room_t>,except_t> room_quick( string_t region ){
    return promise_t<ptr_t<room_t>,except_t>([=](
           res_t<ptr_t<room_t>> res,
           rej_t<except_t> /**/ rej
    ){ if( que.has( region ) ){
        
        ptr_t<room_t> out; uchar x=0x0f;
        auto mem = que[region].raw();

        mem.every([&]( pair_t<string_t,ptr_t<room_t>> item ){
        do{ if  ( item.second->size >= 15 ) /*---*/ { break; }
            elif( item.second->size == 0  ) /*---*/ { break; }
            elif(!item.second->peer.is_available() ){ break; }
                    out = item.second; return false;
        } while(0); return x-->0 ? true : false; });

        if( out.null() ){ 
            mem.move( mem.first(), nullptr );
            rej( "not found" ); return;
        }   res( out );

    return; } rej( "not found" ); }); }

    /*.......................................................................*/

    promise_t<ptr_t<room_t>,except_t> room_create( string_t region ){
    return promise_t<ptr_t<room_t>,except_t>([=](
           res_t<ptr_t<room_t>> res,
           rej_t<except_t> /**/ rej
    ){ do {

        if( region.size() !=2 ){ break; }

        auto rid  = encoder::key::generate( SECRET, 8 );
        auto room = id_to_room( region, rid );
        auto mem  = ptr_t<room_t>(1UL);

        que[region][rid] = mem; mem->room = room; res(mem); 

    return; } while(0); 

        rej( "not found" );

    }); }

    /*.......................................................................*/

    promise_t<ptr_t<room_t>,except_t> room_get( string_t room ){
    return promise_t<ptr_t<room_t>,except_t>([=](
           res_t<ptr_t<room_t>> res,
           rej_t<except_t> /**/ rej
    ){ do {

        auto raw = room_to_id ( room );
        if (!raw.has_value() ){ break; }
        res( raw.value() );

    return; } while(0); 

        rej( "not found" );

    }); }

}

/*────────────────────────────────────────────────────────────────────────────*/

namespace controller { apify_host_t<wss_t> ws_resolver_api(){

    auto app = apify::add<wss_t>();

    /*.......................................................................*/

    app.on( "/create/:region", [=]( apify_t<wss_t> cli ){

        auto dir = path::join( "/prms", cli.params["pid"] );
        auto reg = cli.params["region"].slice( 0, 2 );

        room_create( cli.params["region"] ).then([=]( ptr_t<room_t> room ){

            room->stmp = process::now  () + TIME_MINUTES(2);
            room->peer = cli.get_socket() ; room->size= 1UL;
            room->data = json::parse   ( cli.message );

            cli.emit( "RESOLVE", dir, room_to_string( room ) );

        }).fail([=] ( except_t err ){
            cli.emit( "REJECT", dir, err.what() );
        }); cli.done();

    });

    /*.......................................................................*/

    app.on( "/pong/:room", [=]( apify_t<wss_t> cli ){
        
        room_get( cli.params["room"] ).then([=]( ptr_t<room_t> room ){

            if( room->peer.get_fd()!=cli->get_fd() ){ return; }
            
            room->stmp = process::now() + TIME_MINUTES(2);
            auto obj   = json::parse( cli.message );
            room->size = obj["size"].as<int>();

        }).fail([=]( except_t err ){ 
            cli->free(); 
        }); cli.done ();

    });

    /*.......................................................................*/

    app.on( "/connect/:room", [=]( apify_t<wss_t> cli ){
        
        auto dir = path::join( "/prms", cli.params["pid"] );
        
        room_get( cli.params["room"] ).then([=]( ptr_t<room_t> room ){

            if( room->size >= 15 ) { 
                cli.emit( "REJECT", dir, "room limit reached" );
            return; }

            if( room->peer.is_closed() ){ 
                room->peer = cli.get_socket(); room->size =0UL;
                room->stmp = process::now  ()+ TIME_MINUTES(2);
                cli.emit( "RESOLVE", dir, room_to_string( room ) );
            return; }

            auto addr = room->invk.add([=]( int mode, string_t message ){ 
            switch( mode ){
                case  1: room->size += 1;
                         cli.emit( "RESOLVE", dir, message ); break;
                default: cli.emit( "REJECT" , dir, message ); break; 
            } return -1; });

            auto dir = path::join( "/tnnl", addr, "connect", cli.params["room"] );
            apify::add( room->peer ).emit( cli.method, dir, cli.message );

        }).fail([=] ( except_t err ){
            cli.emit( "REJECT", dir, err.what() );
        }); cli.done();
    
    });

    /*.......................................................................*/

    app.on( "/quic/:region",[=]( apify_t<wss_t> cli ){ 

        auto dir = path::join( "/prms",cli.params["pid"] );

        room_quick( cli.params["region"] ).then([=]( ptr_t<room_t> room ){

            if( room.empty() ){ 
                cli.emit( "REJECT", dir, "not found" );
            return; }

            cli.emit( "RESOLVE", dir, room_to_string(room) );
        
        }).fail([=] ( except_t err ){
            cli.emit( "REJECT", dir, err.what() );
        }); cli.done();
    
    });
    
    app.on( "/info/:room", [=]( apify_t<wss_t> cli ){

        auto dir = path::join( "/prms",cli.params["pid"] );

        room_get( cli.params["room"] ).then([=]( ptr_t<room_t> room ){

            if( room->peer.is_closed() ){ 
                cli.emit( "REJECT", dir, "not found" );
            return; }
            
            cli.emit( "RESOLVE", dir, room_to_string( room ) );
        
        }).fail([=] ( except_t err ){
            cli.emit( "REJECT", dir, err.what() );
        }); cli.done();

    });

    /*.......................................................................*/

    app.on([=]( apify_t<wss_t> cli ){
        auto dir= path::join( "/prms", cli.params["pid"] );
        cli.emit( "REJECT", dir, "not found" );
    });

    /*.......................................................................*/

    process::add( coroutine::add( COROUTINE(){
    coBegin; coDelay(10000); os::memory_trim(); coYield(1); do { 

        if( que.empty() )/*-*/{ break; } auto x = que.raw().get()->data;
        if( x.second.empty() ){ que.erase(x.first); coGoto(1); }
        
        auto b = x.second.raw().get ()->prev==nullptr;
        auto y = x.second.raw().get ()->data; 
                 x.second.raw().prev();

        if( y.second->size >=15 ){ 
            x.second.raw().move( x.second.raw().get(), x.second.raw().last() ); 
        } else {
            if( y.second->stmp<process::now() ){
            if( y.second->peer.is_available() )
              { y.second->peer.close(); }
                x.second.erase( y.first );
        } /**/ }
        
    coGoto( b?0:1 ); } while(0); coAgain }));

    /*.......................................................................*/

    return app;
}}

/*────────────────────────────────────────────────────────────────────────────*/

namespace controller { apify_host_t<wss_t> wss_tunnel__api(){
    
    auto app = apify::add<wss_t>();

    /*.......................................................................*/

    app.on( "/:room/:path",[=]( apify_t<wss_t> cli ){ 
        thread_local static regex_t reg ("RESOLVE|REJECT");
        if( !reg.test( cli.method ) ){ return; }

        auto dir= path::join( "/prms", cli.params["pid"] );
    
        room_get( cli.params["room"] ).then([=]( ptr_t<room_t> room ){

            auto adr = string::to_u64( cli.params["pid"] );
            auto m   = cli.method=="RESOLVE" ? 1 : 0;

            if( room->peer.is_closed() ){ 
                cli.emit( "REJECT", dir, "not found" );
            return; }

            room->invk.emit( adr, m, cli.message ); 

        }).fail([=] ( except_t err ){
            cli.emit( "REJECT", dir, err.what() );
        }); cli.done();

    });

    /*.......................................................................*/

    app.on( "/:room/:path", [=]( apify_t<wss_t> cli ){
        auto dir= path::join( "/prms", cli.params["pid"] );
        
        room_get( cli.params["room"] ).then([=]( ptr_t<room_t> room ){

            if( room->peer.is_closed() ){ 
                cli.emit( "REJECT" , dir, "not found" );
            return; }

            auto raw = room->invk.add([=]( int mode, string_t message ){ 
            switch( mode ){
                case  1: cli.emit( "RESOLVE", dir, message ); break;
                default: cli.emit( "REJECT" , dir, message ); break; 
            } return -1; });

            auto dir=path::join( "/tnnl", raw, cli.params["path"], cli.params["room"] );
            apify::add( room->peer ).emit( cli.method, dir, cli.message ); 

        }).fail([=] ( except_t err ){
            cli.emit( "REJECT" , dir, err.what() );
        }); cli.done(); 
    
    });

    /*.......................................................................*/

    app.on([=]( apify_t<wss_t> cli ){
        auto dir= path::join( "/prms", cli.params["pid"] );
        cli.emit( "REJECT", dir, "not found" );
    });

    /*.......................................................................*/

    return app;

}}

/*────────────────────────────────────────────────────────────────────────────*/

namespace controller { void ws_server( int port ){ try {

    auto ssl = ssl_t( "./ssl/server.key", "./ssl/server.crt" );
    auto app = apify::add<wss_t>();

    auto srv = https::server([=]( https_t cli ){

        if( wss::bind( cli ).has_value() ){

            cli.set_buffer_size( NODEPP_UNBFF_SIZE );
            cli.onDrain.once([=](){ cli.free(); });

            cli.onData([=]( string_t data ){ 
                app.next( cli , data ); 
                cli.set_timeout( TIME_MINUTES(2) );
            }); cli.set_timeout( TIME_MINUTES(2) );

        } else {
        
            cli.write_header( 404, header_t({}) );
            cli.write( "not admitted" );

        }

    }, &ssl, nullptr );

    app.add( "/tnnl/:pid", wss_tunnel__api() );
    app.add( "/room/:pid", ws_resolver_api() );

    auto err = srv.listen( "0.0.0.0", port, [=]( ssocket_t cli ){
        console::log( string::format( "[WSS] wss://0.0.0.0:%d", port ) );
    }); if( !err.has_value() ){ throw err.error(); }

} catch( except_t err ){ 
    console::log  ( "[WSS]", err );
    process::delay(1000);
    process::exit (1); 
} }}

/*────────────────────────────────────────────────────────────────────────────*/
