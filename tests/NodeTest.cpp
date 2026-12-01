//
// Created by seb on 01/12/2026.
//

#include <gtest/gtest.h>
#include <include/Helper.hpp>
#include <src/NEATER/NEAT/Node.hpp>

TEST(Node, ActivationIsZeroWithoutInput) {
	Node node(0, 0.0f);
	node.activate();
	EXPECT_FLOAT_EQ(node.value, 0.0f);
	EXPECT_FLOAT_EQ(node.activated, 0.0f);
}

TEST(Node, ActivationSumsEnabledConnectionsOnly) {
	auto from = std::make_shared<Node>(0, 1.0f);
	auto to = std::make_shared<Node>(1, 0.0f);
	auto enabled = std::make_shared<Connection>(0);
	enabled->from = from;
	enabled->weight = 0.5f;
	auto disabled = std::make_shared<Connection>(1);
	disabled->from = from;
	disabled->weight = 100.0f;
	disabled->status = false;
	to->connectionFrom = {enabled, disabled};

	to->activate();
	EXPECT_FLOAT_EQ(to->value, 0.5f);
	EXPECT_FLOAT_EQ(to->activated, ACTIVATION(0.5f));
}

TEST(Node, DontActivateKeepsTheValue) {
	Node input(0, 0.75f);
	input.dontActivate = true;
	input.activate();
	EXPECT_FLOAT_EQ(input.activated, 0.75f);
}

TEST(Node, ActivationIsBoundedAndOdd) {
	EXPECT_NEAR(ACTIVATION(50.0f), 1.0f, 1e-5);
	EXPECT_NEAR(ACTIVATION(-50.0f), -1.0f, 1e-5);
	EXPECT_NEAR(ACTIVATION(0.3f), -ACTIVATION(-0.3f), 1e-6);
}
