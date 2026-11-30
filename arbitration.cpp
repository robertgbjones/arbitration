/*
 * Question 2
 * Given 2 UDP streams, A and B, we would like to implement a consumer who
 *   receives all messages in order of sequence number.
 * Streams A and B are redundant, meaning both streams will be sent all of the
 *   same messages.
 * Please implement the below class, adding any members or helper functions
 *   necessary.
 * The passMessageToConsumer method should be called by onMessage every time
 *   it has the next message available.
 * For simplification, you can assume you will always receive at least one copy
 *   of each message
 * You should focus on performance
 * You may use the std libraries or STL, as well as any features through C++20
 */

//  
//  "I  have  only made this letter longer because I have not had the time
//  to make it shorter."
//  
//           Blaise Pascal - The Provincial Letters
//  
//  Commentary...
//  
//  This  is  a vanilla feed arbitration question, and the key performance
//  question is how to cache out  of  sequence  messages.  I've  chosen  a
//  deque,  the other obvious choice is a ring buffer.  My choice is some-
//  what pragmatic, given limited  time,  since  it's  an  STL  container,
//  whereas   I'd  have  to  implement  a ring buffer, including insertion
//  since neither feed is necessarily in order.
//  
//  There's  also  a  question  around how to locate the correct insertion
//  point. I chose lower_bound, a reverse linear find would also have been
//  a  reasonable  choice.  Which is best depends on how out of order mes-
//  sages generally are.
//  
//  A  minor point is to pass the message around as  reference  to  struc-
//  ture, rather than three separate arguments.
//  

#include <cstdint>
#include <iostream>
#include <deque>
#include <algorithm>

class StreamHandler {
    struct Message {
        Message(
                uint64_t seqnum,
                const char * bytes,
                std::size_t byteCount
            ) : 
            seqnum( seqnum ), 
            bytes( bytes ), 
            byteCount( byteCount ) 
        { }
        uint64_t seqnum;
        const char * bytes;
        std::size_t byteCount;
    };

    std::deque<Message> unConsumed;
    uint64_t next_seqnum = 1;

    void passMessageToConsumer( const Message & message ) {
        std::cout << "Consumer received message " << message.seqnum << "\n";
    }

    void discard( ) const { /* intentionally empty */ }

    bool next_queued_is_next_reqd( ) const { return not unConsumed.empty( ) and unConsumed.front( ).seqnum == next_seqnum; }

    void flush_one_message( )
    {
        passMessageToConsumer( unConsumed.front( ) );
        ++ next_seqnum;
        unConsumed.pop_front( );
    }

    void flush( ) { while ( next_queued_is_next_reqd( ) ) flush_one_message( ); }

    void send_and_flush( const Message & message ) 
    {
        passMessageToConsumer( message );
        ++ next_seqnum;
        flush( );
    }

    void cache_if_not_duplicate( const Message & message )
    {
        auto insert_at = std::ranges::lower_bound( unConsumed, message.seqnum, {}, & Message::seqnum );
        if ( insert_at == unConsumed.end( ) or insert_at -> seqnum != message.seqnum ) {
            unConsumed.insert( insert_at, message );
        }
    }

public:

    void onMessage(const char, const uint64_t seqnum,
                   const char* bytes, const std::size_t byteCount)
    {
        Message message { seqnum, bytes, byteCount };

        if ( seqnum < next_seqnum ) return discard( );
        if ( message.seqnum == next_seqnum ) return send_and_flush( message );
        return cache_if_not_duplicate( message );
    }
};

int main() {
    StreamHandler handler;
    handler.onMessage('A', 1, "Msg 1", 5);
    handler.onMessage('B', 1, "Msg 1", 5);
    handler.onMessage('B', 2, "Msg 2", 5);
    handler.onMessage('A', 2, "Msg 2", 5);
    handler.onMessage('B', 5, "Msg 5", 5);
    handler.onMessage('A', 4, "Msg 4", 5);
    handler.onMessage('A', 3, "Msg 3", 5);
    handler.onMessage('A', 5, "Msg 5", 5);
    handler.onMessage('B', 3, "Msg 3", 5);
    handler.onMessage('B', 4, "Msg 4", 5);

    return 0;
}
