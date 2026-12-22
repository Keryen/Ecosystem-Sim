// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "EcoPlanAction.h"

/**
 * Whether Plan records traces; off in Shipping builds. To change it, define it for every module in a Build.cs:
 * Plan is compiled once, so setting it in one file has no effect on it.
 */
#ifndef ECOPLANNER_WITH_TRACE
#define ECOPLANNER_WITH_TRACE !UE_BUILD_SHIPPING
#endif

/** What a trace entry records. */
enum class EEcoTraceEvent : uint8
{
	/** A node was expanded. */
	Expanded,

	/** A child was not added: a path to the same state with no more actions, costing no more, already exists. */
	SkippedDominated,

	/** A node at MaxDepth had at least one child in a new state, and its children were cut. */
	DepthCut,

	/** An action failed FEcoPlanRequest::WorldCheck; the entry holds the node it was tried on. */
	FailedWorldCheck,

	/**
	 * An action makes a needed fact right but another needed fact wrong,
	 * so it was not applied; the entry holds the node it was tried on.
	 */
	UndoesNeededFact,

	/**
	 * A child was not added: it would need a fact both true and false.
	 * The entry holds the child; the fact is set in both masks.
	 */
	NeedsFactBothWays,
};

/** One step of a search, as plain data with ids only. */
struct ECOPLANNER_API FEcoTraceEntry
{
	/** What happened. */
	EEcoTraceEvent Event = EEcoTraceEvent::Expanded;

	/** The action that produced the node, or the skipped or failed action; INDEX_NONE for the root. */
	FEcoActionIndex Action = INDEX_NONE;

	/** Facts the node, or the skipped child, still needs true; bit Id for fact Id. */
	uint64 NeededTrue = 0;

	/** Facts the node, or the skipped child, still needs false; bit Id for fact Id. */
	uint64 NeededFalse = 0;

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
