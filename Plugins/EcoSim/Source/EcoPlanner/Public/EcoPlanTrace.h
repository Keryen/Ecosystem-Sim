// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoPlanAction.h"

/**
 * Whether searches can be traced. Off in Shipping builds.
 * To change it, define it in a Build.cs: a define in a single file would not reach the search's own code.
 */
#ifndef ECOPLANNER_WITH_TRACE
#define ECOPLANNER_WITH_TRACE !UE_BUILD_SHIPPING
#endif

/** What a trace entry records. */
enum class EEcoTraceEvent : uint8
{
	/** A node was expanded. */
	Expanded,

	/** A child was skipped: its state was already reached with no more actions and at no higher cost. */
	SkippedDominated,

	/** A node at MaxDepth was not expanded, although at least one child would have been a new state. */
	DepthCut,

	/** An action was skipped, as it makes another needed fact wrong. The entry describes the node it was tried on. */
	UndoesNeededFact,

	/**
	 * A child was skipped: it would need the same fact both true and false.
	 * The entry describes the child, with that fact set in both masks.
	 */
	NeedsFactBothWays,
};

/** One step of a search. */
struct ECOPLANNER_API FEcoTraceEntry
{
	/** What happened. */
	EEcoTraceEvent Event = EEcoTraceEvent::Expanded;

	/** The action that led to the node, or the one that was skipped. INDEX_NONE for the root. */
	FEcoActionIndex Action = INDEX_NONE;

	/** Facts that must be true at this node, or at the skipped child. Bit N is fact N. */
	uint64 NeededTrue = 0;

	/** Facts that must be false at this node, or at the skipped child. Bit N is fact N. */
	uint64 NeededFalse = 0;

	/** Number of actions from the root. */
	int32 Depth = 0;

	/** Total cost of the actions from the root. */
	float G = 0.f;
};

/** The steps of one search, filled by Plan. Stays empty if ECOPLANNER_WITH_TRACE is off. */
struct ECOPLANNER_API FEcoPlanTrace
{
	/** Steps in the order they happened. */
	TArray<FEcoTraceEntry> Entries;
};
