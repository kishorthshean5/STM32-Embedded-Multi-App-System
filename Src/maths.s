// Math routines for Calculator app
.syntax unified
.cpu cortex-m33
.thumb
.section .text
// uint32_t Increment(uint32_t num);
.global Increment
.type Increment, %function
Increment:
	add r0, r0, #1
	bx lr
// uint32_t Decrement(uint32_t num);
.global Decrement
.type Decrement, %function
Decrement:
	sub r0, r0, #1
	bx lr
//uint32_t classicFour(uint32_t op, uint32_t num1, uint32_t num2);
.global classicFour
.type classicFour, %function
classicFour:
	cmp r0, #1
	it eq
	addeq r3, r1, r2
	cmp r0, #2
	it eq
	subeq r3, r1, r2
	cmp r0, #3
	it eq
	muleq r3, r1, r2
	cmp r0, #4
	it eq
	udiveq r3, r1, r2
	mov r0, r3
	bx lr
//uint32_t gcd(uint32_t num1, uint32_t num2);
.global gcd
.type gcd, %function
gcd:
	cmp r0, r1
	beq end
	blo less
	sub r0, r0, r1
	b gcd
	less: sub r1, r1, r0
	b gcd
	end:
	bx lr

//uint32_t Factorial(uint32_t num);
.global Factorial
.type Factorial, %function
Factorial:
	mov r1, #1
	cmp r0, #2
	blt end
	loop: mul r1, r0, r1
		subs r0, r0, #1
		bne loop
		mov r0, r1
	endf: bx lr
	mov r0, #6
	bl Factorial
	mov r4, r0
//uint32_t Fibonacci(uint32_t num);
.global Fibonacci
.type Fibonacci, %function
Fibonacci:
	cmp r0, #1
	bgt recursive
	mov r0, #1
	bx lr
	recursive:
	push {r4, r5, lr}
	mov r4, r0
	sub r0, r4, #1
	bl Fibonacci
	mov r5, r0
	sub r0, r4, #2
	bl Fibonacci
	add r0, r0, r5
	pop {r4, r5, pc}
//uint32_t Sort(uint32_t *A, uint32_t n);
.global Sort
.type Sort, %function
Sort:
	push {r4-r7, lr}
	mov r4, r0
	mov r5, r1
	cmp r5, #1
	ble done
	mov r6, #0
	loop1:
		sub r7, r5, #1
		sub r7, r7, r6
		mov r3, #0
	loop2:
		cmp r3, r7
		bge nextLoop1
		ldr r0, [r4, r3, lsl #2]
		add r1, r3, #1
		ldr r2, [r4, r1, lsl #2]
		cmp r0, r2
		ble noSwap
		str r2, [r4, r3, lsl #2]
		str r0, [r4, r1, lsl #2]
	noSwap:
		add r3, r3, #1
		b loop2
	nextLoop1:
		add r6, r6, #1
		sub r7, r5, #1
		cmp r6, r7
		blt loop1
	done: pop {r4-r7, pc}

.global Average
.type Average, %function
.thumb_func
Average:
    cmp     r1, #0              // Return 0 if count is 0
    beq     .Laverage_zero

    movs    r2, #0              // total = 0
    movs    r3, #0              // i = 0

.Laverage_loop:
    ldr     r12, [r0, r3, lsl #2]  // Load numbers[i]
    add     r2, r2, r12            // total += numbers[i]
    adds    r3, r3, #1             // i++
    cmp     r3, r1
    blo     .Laverage_loop         // Continue while i < count

    movs    r3, #10
    mul     r2, r2, r3             // total *= 10
    udiv    r0, r2, r1             // return total / count
    bx      lr

.Laverage_zero:
    movs    r0, #0
    bx      lr

.size Average, .-Average
