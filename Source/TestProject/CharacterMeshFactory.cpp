// Fill out your copyright notice in the Description page of Project Settings.


#include "CharacterMeshFactory.h"

USkeletalMesh* CharacterMeshFactory::CreateMesh()
{
	USkeletalMesh* mesh = NewObject<USkeletalMesh>();
	return mesh;
}

CharacterMeshFactory::CharacterMeshFactory()
{
}

CharacterMeshFactory::~CharacterMeshFactory()
{
}
