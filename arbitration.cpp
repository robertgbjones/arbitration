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

public:

    StreamHandler( )
    {
        unConsumed.push_back( { 0, 0, 0 } ); // So there's always an unConsumed.front( )
    }

    void onMessage(const char /* stream */, const uint64_t seqnum,
                   const char* bytes, const std::size_t byteCount)
    {
        if ( seqnum < next_seqnum ) {
            //  
            //  We're past this seq num already, discard the message.
            //  
            return;
        }

        Message message { seqnum, bytes, byteCount };

        if ( message.seqnum == next_seqnum ) {
            //  
            //  This  is the message we're waiting for, send it and flush as many mes-
            //  sages as possible from cache.
            //  
            passMessageToConsumer( message );
            while ( true ) {
                ++ next_seqnum;
                if ( unConsumed.front( ).seqnum == next_seqnum ) {
                    passMessageToConsumer( unConsumed.front( ) );
                    unConsumed.pop_front( );
                }
                else
                    break;
            }
            return;
        }

        //  
        //  This  message is out of order ahead, we must cache it if it's not a du-
        //  plicate.
        //  
        auto insert_at = std::ranges::lower_bound( unConsumed, message.seqnum, {}, & Message::seqnum );
        if ( insert_at != unConsumed.end( ) && insert_at -> seqnum == message.seqnum ) {
            //  
            //  This message is a duplicate, discard it.
            //  
            return;
        }
        //  
        //  This message is ahead, out of order, not a duplicate, so cache it.
        //  
        unConsumed.insert( insert_at, message );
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
