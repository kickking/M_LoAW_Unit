// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "UnitSelectableInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UUnitSelectableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class M_LOAW_UNIT_API IUnitSelectableInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	virtual void SelectUnit(const bool Select)
	{

	}

	/*virtual bool IsSelectUnit()
	{
		return false;
	}*/
};
