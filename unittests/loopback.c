#include <check.h>
#include <string.h>

#include "../include/csp/csp.h"
#include "../include/csp/csp_buffer.h"
#include "../include/csp/interfaces/csp_if_lo.h"

#include "../src/csp_qfifo.h"

#define TEST_ADDR 10
#define TEST_PORT 7

/* A packet sent to our own address never goes through the routing table, so
   the loopback path has to apply the interface address itself. Otherwise the
   receiver sees source 0 and its reply goes to node 0. */
START_TEST(test_loopback_applies_interface_address_to_source)
{
	csp_init();
	csp_if_lo.addr = TEST_ADDR;

	csp_packet_t * packet = csp_buffer_get(0);
	ck_assert_ptr_nonnull(packet);
	memcpy(packet->data, "ping", 4);
	packet->length = 4;

	csp_id_t idout = {.pri = 2, .src = 0, .dst = TEST_ADDR, .dport = TEST_PORT, .sport = 40};
	csp_send_direct(&idout, packet, NULL);

	csp_qfifo_t rx;
	ck_assert_int_eq(csp_qfifo_read(&rx), CSP_ERR_NONE);
	ck_assert_ptr_eq(rx.iface, &csp_if_lo);
	ck_assert_uint_eq(rx.packet->id.src, TEST_ADDR);
	ck_assert_uint_eq(rx.packet->id.dst, TEST_ADDR);

	/* The caller's identifier is left alone, like on the routed path. */
	ck_assert_uint_eq(idout.src, 0);

	csp_buffer_free(rx.packet);
	csp_if_lo.addr = 0;
}
END_TEST

/* A source the caller chose explicitly is kept. */
START_TEST(test_loopback_keeps_explicit_source)
{
	csp_init();
	csp_if_lo.addr = TEST_ADDR;

	csp_packet_t * packet = csp_buffer_get(0);
	ck_assert_ptr_nonnull(packet);
	packet->length = 1;

	csp_id_t idout = {.pri = 2, .src = 3, .dst = TEST_ADDR, .dport = TEST_PORT, .sport = 40};
	csp_send_direct(&idout, packet, NULL);

	csp_qfifo_t rx;
	ck_assert_int_eq(csp_qfifo_read(&rx), CSP_ERR_NONE);
	ck_assert_uint_eq(rx.packet->id.src, 3);

	csp_buffer_free(rx.packet);
	csp_if_lo.addr = 0;
}
END_TEST

Suite * loopback_suite(void)
{
	Suite * s = suite_create("Loopback");
	TCase * tc = tcase_create("loopback");
	tcase_add_test(tc, test_loopback_applies_interface_address_to_source);
	tcase_add_test(tc, test_loopback_keeps_explicit_source);
	suite_add_tcase(s, tc);
	return s;
}
