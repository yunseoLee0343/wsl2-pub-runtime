# SPEC-0002: Dumb Thread Baseline

## Goal
Establish a standalone C++20 static-partition fork/join execution baseline.

## Requirements
- Accept worker count N > 0 and total work W >= 0 as decimal CLI arguments.
- Use exactly N jthreads on successful launch; permit empty ranges.
- Partition [0,W) into contiguous disjoint ranges with sizes differing by at most one.
- Accumulate private completion counts and unsigned dummy checksums.
- Capture worker exceptions with exception_ptr; publish into distinct preallocated slots.
- Join all started workers before reading results or destroying result storage.
- Report every captured worker exception after successful launch, and fail on any exception or count mismatch.
- Reject invalid or overflowing input and report launch/allocation errors.

## Acceptance criteria
- Valid inputs exit zero with completed=W and partition-independent checksum.
- Zero work, uneven division, and N>W succeed.
- Invalid input exits nonzero.
- Injected exceptions in multiple workers are reported and result in nonzero exit.
- Existing bootstrap target remains unchanged.

## Non-goals
Affinity, pinning, scheduling control, thread pool, cancellation, hardware optimization, tensors, custom allocators.

## Verification
GCC 14.2 Linux container: strict C++20 compilation; 30 valid count/checksum cases and 7 invalid cases passed. Temporary fault-injected copy reported two worker exceptions and exited 1. Native WSL2, resource exhaustion and sanitizer checks not verified.
