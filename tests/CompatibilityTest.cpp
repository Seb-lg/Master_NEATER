//
// Created by seb on 01/12/2026.
//

#include <gtest/gtest.h>
#include <include/Helper.hpp>
#include <src/NEATER/NEAT/NeuralNetwork.hpp>

TEST(Compatibility, EmptyNetworksAreIdentical) {
	auto a = std::make_shared<NeuralNetwork>(2, 2);
	auto b = std::make_shared<NeuralNetwork>(2, 2);
	EXPECT_FLOAT_EQ(a->evaluateCloseness(b), 0.0f);
}

/// Only the mean weight difference of the matching genes counts
TEST(Compatibility, MatchingGenesUseTheMeanWeightDifference) {
	auto a = std::make_shared<NeuralNetwork>(2, 1);
	auto b = std::make_shared<NeuralNetwork>(2, 1);
	a->createConnection(a->inputs[0], a->outputs[0])->weight = 1.0f;
	a->createConnection(a->inputs[1], a->outputs[0])->weight = 1.0f;
	b->createConnection(b->inputs[0], b->outputs[0])->weight = 2.0f;
	b->createConnection(b->inputs[1], b->outputs[0])->weight = 0.0f;
	/// |1-2| and |1-0|: opposite differences must not cancel out
	EXPECT_FLOAT_EQ(a->evaluateCloseness(b), COMPAT_WEIGHT * 1.0f);
}

TEST(Compatibility, DisjointGenesAreNormalisedByTheBiggestGenome) {
	auto a = std::make_shared<NeuralNetwork>(3, 1);
	auto b = std::make_shared<NeuralNetwork>(3, 1);
	a->createConnection(a->inputs[0], a->outputs[0]);
	a->createConnection(a->inputs[1], a->outputs[0]);
	a->createConnection(a->inputs[2], a->outputs[0]);
	b->createConnection(b->inputs[0], b->outputs[0]);
	/// 2 genes only in a, N = 3, same weights on the matching one
	EXPECT_FLOAT_EQ(a->evaluateCloseness(b), COMPAT_GENES * 2.0f / 3.0f);
}

TEST(Compatibility, IsSymmetric) {
	auto a = std::make_shared<NeuralNetwork>(3, 1);
	auto b = std::make_shared<NeuralNetwork>(3, 1);
	a->createConnection(a->inputs[0], a->outputs[0])->weight = 0.5f;
	a->createConnection(a->inputs[2], a->outputs[0])->weight = 0.1f;
	b->createConnection(b->inputs[0], b->outputs[0])->weight = -0.5f;
	b->createConnection(b->inputs[1], b->outputs[0])->weight = 0.9f;
	EXPECT_FLOAT_EQ(a->evaluateCloseness(b), b->evaluateCloseness(a));
}
