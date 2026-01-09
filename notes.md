

**Points to ponder upon**:
1. the `enqueue()` calls are made by the main thread itself. This poses a serious security risk. If the buffer becomes full before all enqueue() calls are made, and the consumer (worker) threads failed to get created, then the program will stall as the main thread itelf keeps waiting for the `not_full` condition variable to be signaled. This can be avoided if separate producer thread is made, and the main thread acts either as a coordinator, or creates a separate coordinator thread, this way, some conditions can be checked (like successful creation of workers, timer limit for full buffer, etc. ) and the program can exit in a graceful way. 

**c-style pseudocode**
```c

/* producer - the one dividing into chunks */
producer {
    int start = 2;
    while( start <= rt(n) && !atomic_load(global_exit)) {
        mutex_lock( &m );
        while( q.size() == Q_CAP ) {
            cond_wait( &remove, &m );
        }
        /* after waiting, check if the signal was becuase of consumer removing, or another thread broadcasting on `remove` due to global_exit trigger */
        if( !atomic_load(global_exit) ) {
            q.push(start);
            cond_broadcast( &fill );
        }
        mutex_unlock( &m );
        start = start + chunk_size;
    }
}

/* consuer thread */
consumer {
    while( !atomic_load(global_exit)) {
        mutex_lock( &m );
        while( q.size() == 0 ) {
            cond_wait( &fill, &m );
        }
        /* after waiting, check if the signal was becuase of producer filling, or another thread broadcasting on `fill` due to global_exit trigger */
        if( !atomic_load(global_exit) ) {
            int start = q.pop();
            cond_broadcast( &remove );
        }
        mutex_unlock( &m );
        /* perform sequential check on all nos. in the interval [start, max(start + chunk_size - 1, rt(n))], set global_exit flag if factor found */
        compute(start);
    }

}

compute(int start) {
    int end = max(start + chunk_size - 1, rt(n) );
    int curr = start;

    while( curr <= end && !atomic_load(global_exit) ) {
        if( n % curr == 0 ) {
            mutex_lock( &cleanup );

            cond_broadcast( &fill );
            cond_braodcast( &remove );

            atomic_store( &factor_one, curr );
            atomic_store( &global_exit, 1 );

            mutex_unlock( &cleanup );
        }
        else {
            curr++;
        }
    }
}

atomic_bool global_exit;
int factor_one;
queue q;
main() {
    input { // scope assumed global for pseudocode purpose
        n, // the composite number to factor
        chunk_size, // chunksize
        workers, // num_workers 
        Q_CAP // queue cap
    };
    
    /* initialise global vars */
    global_exit = 0;
    factor_one = -1;
    initialise_queue(q);
    /* one producer, wokers - 1 consumers (consumer task is more intensive) */
    p_tid = thread_create(producer);
    c_tid[0] = thread_create(consumer); // atleast one consumer required

    for( int w = 1; w < workers - 1; w++ ) {
        c_tid[w] = thread_create(consumer);
    }

    /* join the threads */
    thread_join(p_tid);
    thread_join(c_tid[0]);

    for( int w = 1; w < workers - 1; w++ ) {
        thread_join(c_tid[w]);
    }

    factor_two = n/factor_one;
    print( factor_one, factor_two );
    return 0;
}
```