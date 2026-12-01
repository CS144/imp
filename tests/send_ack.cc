#include "random.hh"
#include "sender_test_harness.hh"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

using namespace std;

int main()
{
  try {
    auto rd = get_random_engine();

    {
      TCPConfig cfg;
      const Wrap32 isn( rd() );
      cfg.isn = isn;

      TCPSenderTestHarness test { "Repeat ACK is ignored", cfg };
      test.execute( Push {} );
      test.execute( ExpectMessage {}.with_no_flags().with_syn( true ).with_payload_size( 0 ).with_seqno( isn ) );
      test.execute( ExpectNoSegment {} );
      test.execute( AckReceived { Wrap32 { isn + 1 } } );
      test.execute( Push { "a" } );
      test.execute( ExpectMessage {}.with_no_flags().with_data( "a" ) );
      test.execute( ExpectNoSegment {} );
      test.execute( AckReceived { Wrap32 { isn + 1 } } );
      test.execute( ExpectNoSegment {} );
      test.execute( HasError { false } );
    }

    {
      TCPConfig cfg;
      const Wrap32 isn( rd() );
      cfg.isn = isn;

      TCPSenderTestHarness test { "Old ACK is ignored", cfg };
      test.execute( Push {} );
      test.execute( ExpectMessage {}.with_no_flags().with_syn( true ).with_payload_size( 0 ).with_seqno( isn ) );
      test.execute( ExpectNoSegment {} );
      test.execute( AckReceived { Wrap32 { isn + 1 } } );
      test.execute( Push { "a" } );
      test.execute( ExpectMessage {}.with_no_flags().with_data( "a" ) );
      test.execute( ExpectNoSegment {} );
      test.execute( AckReceived { Wrap32 { isn + 2 } } );
      test.execute( ExpectNoSegment {} );
      test.execute( Push { "b" } );
      test.execute( ExpectMessage {}.with_no_flags().with_data( "b" ) );
      test.execute( ExpectNoSegment {} );
      test.execute( AckReceived { Wrap32 { isn + 1 } } );
      test.execute( ExpectNoSegment {} );
      test.execute( HasError { false } );
    }

    // credit for test: Jared Wasserman (2020)
    {
      TCPConfig cfg;
      const Wrap32 isn( rd() );
      cfg.isn = isn;

      TCPSenderTestHarness test { "Impossible ackno (beyond next seqno) is ignored", cfg };
      test.execute( Push {} );
      test.execute( ExpectMessage {}.with_no_flags().with_syn( true ).with_payload_size( 0 ).with_seqno( isn ) );
      test.execute( ExpectSeqnosInFlight { 1 } );
      test.execute( AckReceived { Wrap32 { isn + 2 } }.with_win( 1000 ) );
      test.execute( ExpectSeqnosInFlight { 1 } );
      test.execute( HasError { false } );
    }

    // credit: Jad Bitar
    {
      TCPConfig cfg;
      const Wrap32 isn( rd() );
      cfg.isn = isn;
      TCPSenderTestHarness test { "Cumulative ACK removes all acknowledged segments", cfg };
      // establish connection
      test.execute( Push {} );
      test.execute( ExpectMessage {}.with_syn( true ).with_payload_size( 0 ).with_seqno( isn ) );
      test.execute( AckReceived { Wrap32 { isn + 1 } }.with_win( 10000 ) );
      test.execute( ExpectSeqnosInFlight { 0 } );
      test.execute( Push { string( 5000, 'x' ) } );
      test.execute( ExpectMessage {}.with_payload_size( 1000 ).with_seqno( isn + 1 ) );
      test.execute( ExpectMessage {}.with_payload_size( 1000 ).with_seqno( isn + 1001 ) );
      test.execute( ExpectMessage {}.with_payload_size( 1000 ).with_seqno( isn + 2001 ) );
      test.execute( ExpectMessage {}.with_payload_size( 1000 ).with_seqno( isn + 3001 ) );
      test.execute( ExpectMessage {}.with_payload_size( 1000 ).with_seqno( isn + 4001 ) );
      test.execute( ExpectNoSegment {} );
      test.execute( ExpectSeqnosInFlight { 5000 } );
      test.execute( AckReceived { Wrap32 { isn + 3001 } }.with_win( 10000 ) );
      test.execute( ExpectSeqnosInFlight { 2000 } );
      test.execute( AckReceived { Wrap32 { isn + 5001 } }.with_win( 10000 ) );
      test.execute( ExpectSeqnosInFlight { 0 } );
    }

    // Kevin Lai (updated from Jared Wasserman's test case above) 
    {
      TCPConfig cfg;
      const Wrap32 isn( rd() );
      cfg.isn = isn;

      TCPSenderTestHarness test { "Impossible ackno (beyond next seqno) is ignored", cfg };
      test.execute( Push {} );
      test.execute( ExpectMessage {}.with_no_flags().with_syn( true ).with_payload_size( 0 ).with_seqno( isn ) );
      test.execute( ExpectSeqnosInFlight { 1 } );
      test.execute( AckReceived { Wrap32 { isn } }.with_win( 1000 ) );
      test.execute( Push { "a" } );
      test.execute( ExpectMessage {}.with_no_flags().with_data( "a" ) );
      test.execute( ExpectNoSegment {} );
      test.execute( AckReceived { Wrap32 { isn + 3 } }.with_win( 1000 ) );
      test.execute( ExpectSeqnosInFlight { 2 } );
      test.execute( HasError { false } );
    }
  } catch ( const exception& e ) {
    cerr << e.what() << "\n";
    return 1;
  }

  return EXIT_SUCCESS;
}
