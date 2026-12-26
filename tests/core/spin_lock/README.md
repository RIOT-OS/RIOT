# Spin Lock Test

This test checks the spin lock API (`spin_lock_irqsave()` /
`spin_unlock_irqrestore()`):

1. Taking a lock disables interrupts, releasing it restores the previous
   interrupt state.
2. Two different locks can be nested; interrupts stay disabled until the outer
   lock is released.
3. Without the lock, a timer ISR that takes the same lock fires between the
   main thread setting the variables *a* and *b*. This verifies the test setup.
4. With the lock held across setting *a* and *b*, the ISR is deferred until the
   lock is released and thus sees both new values.
