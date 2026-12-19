#include <platform.h>

extern "C" {
    void produce(chanend ready);
    void send_blocks(chanend ready, streaming chanend data);
    void receive_blocks(streaming chanend data);
}

int main(void)
{
    chan ready;
    streaming chan data;
    par {
        on tile[0]: produce(ready);
        on tile[0]: send_blocks(ready, data);
        on tile[1]: receive_blocks(data);
    }
    return 0;
}
