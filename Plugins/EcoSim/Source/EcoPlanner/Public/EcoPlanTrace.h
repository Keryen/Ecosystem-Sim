// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoActionDef.h"

/** Whether Plan records traces; off in Shipping builds unless set before this header. */
#ifndef ECOPLANNER_WITH_TRACE
#define ECOPLANNER_WITH_TRACE !UE_BUILD_SHIPPING
#endif

/** What a trace entry records. */
enum class EEcoTraceEvent : uint8
{
	/** A node was expanded. */
	Expanded,

	/** A child was not added: a path to the same state and depth costing no more already exists. */
	SkippedNotCheaper,

	/** A node at MaxDepth had children that could apply, and they were cut. */
	DepthCut,
};

/** One step of a search, as plain data with ids only. */
struct ECOPLANNER_API FEcoTraceEntry
{
	/** What happened. */
	EEcoTraceEvent Event = EEcoTraceEvent::Expanded;

	/** The action that produced the node, or the skipped action; INDEX_NONE for the root. */
	FEcoActionIndex Action = INDEX_NONE;

	/** Unsatisfied facts of the node, or of the skipped child. */
	uint64 Unsatisfied = 0;

	/** Actions from the root. */
	int32 Depth = 0;

	/** Summed action cost from the root. */
	float G = 0.f;
};

/** A search's steps, filled by Plan when one is passed; stays empty when ECOPLANNER_WITH_TRACE is off. */
struct ECOPLANNER_API FEcoPlanTrace
{
	/** Steps in the order they happened. */
	TArray<FEcoTraceEntry> Entries;
};
