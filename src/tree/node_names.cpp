#include "node_names.hpp"
#include "misc.hpp"
#include "cpptree.hpp"
#include "sctree.hpp"
#include "localtree.hpp"

#include <map>
#include <list>

const AvailableNodeData::NameToTagMapType &AvailableNodeData::GetNameToTagMap()
{
	if( name_to_tag_map.empty() )
		InitialiseMap();
	
	return name_to_tag_map;
}


const AvailableNodeData::TagToNameMapType &AvailableNodeData::GetTagToNameMap()
{
	if( tag_to_name_map.empty() )
		InitialiseMap();
	
	return tag_to_name_map;
}


const AvailableNodeData::NamespaceBlock *AvailableNodeData::GetNodeNamesRoot()
{
	if( node_names_root.sub_blocks.empty() )
		InitialiseMap();	
		
	return &node_names_root;
}


shared_ptr<Node> AvailableNodeData::MakeNode(NodeTag t) const 
{
	switch(t)
	{
#define NODE(NS, NAME) \
	case NodeTag::NS##_##NAME: \
		return shared_ptr<Node>( new NS::NAME ); 
#include "node_names.inc"			
#define PREFIX(TOK, TEXT, NAME, BASE, CAT, PROD, ASSOC, TOKEN) NODE(CPPTree, NAME)
#define POSTFIX(TOK, TEXT, NAME, BASE, CAT, PROD, ASSOC, TOKEN) NODE(CPPTree, NAME)
#define INFIX(TOK, TEXT, NAME, BASE, CAT, PROD, ASSOC, TOKEN) NODE(CPPTree, NAME)
#include "operator_data.inc"
#undef NODE
	}
	
	// By design we should have a case for every value of the node enum
	ASSERTFAIL("Invalid value for node enum"); 
}


shared_ptr<TreePtrInterface> AvailableNodeData::MakeTreePtr(NodeTag t) const
{
	switch(t)
	{
#define NODE(NS, NAME) \
	case NodeTag::NS##_##NAME: \
		return make_shared<TreePtr<NS::NAME>>(); 
#include "node_names.inc"			
#define PREFIX(TOK, TEXT, NAME, BASE, CAT, PROD, ASSOC, TOKEN) NODE(CPPTree, NAME)
#define POSTFIX(TOK, TEXT, NAME, BASE, CAT, PROD, ASSOC, TOKEN) NODE(CPPTree, NAME)
#define INFIX(TOK, TEXT, NAME, BASE, CAT, PROD, ASSOC, TOKEN) NODE(CPPTree, NAME)
#include "operator_data.inc"
#undef NODE
	}

	// By design we should have a case for every value of the node enum
	ASSERTFAIL("Invalid value for node enum");	
}


NodeTag AvailableNodeData::GetTagOfNode(TreePtr<Node> node) const
{	
	// Jumping through hoops to avoid having to add a virtual to all the nodes
	string name = GetInnermostTemplateParam(Traceable::TypeIdName(*node));
	list<string> name_parts = Split( name, "::" );
	return name_to_tag_map.at(name_parts);
}


list<string> AvailableNodeData::GetKeywords() const
{
	if( keyword_to_tag_map.empty() )
		InitialiseMap();

	set<string> ss; // keyword_to_tag_map is multimap so uniquify
	for( auto p : keyword_to_tag_map )
		ss.insert( p.first );
	return ToList(ss);
}


optional<NodeTag> AvailableNodeData::TryGetByKeywordIfToken( string keyword ) const
{
	if( keyword_to_tag_map.empty() )
		InitialiseMap();

    auto [it_begin, it_end] = keyword_to_tag_map.equal_range(keyword);
    set<NodeTag> found;
    for( auto it = it_begin; it != it_end; ++it ) try 
    {
		NodeTag tag = it->second;
		// throws or returns TOK_NEVER if no token
		auto node_signifier_token = any_cast<YY::VNLangParser::token::token_kind_type>(tag_to_node_map.at(tag)->GetSignifierToken());
		if( node_signifier_token != YY::VNLangParser::token::TOK_NEVER ) 
			found.insert( tag );
	} catch( Syntax::UnimplementedToken & ) {}
							
	if( found.size()>1 )
		FTRACE("Found multiple matches to keyword \"")(keyword)("\" with tokens\n"); // extra info for when SoloElementOf() fails
								
	if( found.empty() )
		return {};
	else	
		return SoloElementOf(found); // Ambiguous if more than one node with a token shares the same keyword
}


void AvailableNodeData::InitialiseMap()
{
	name_to_tag_map =
	{
#define NODE(NS, NAME) { {#NS, #NAME}, NodeTag::NS##_##NAME },
#include "node_names.inc"	
#define PREFIX(TOK, TEXT, NAME, BASE, CAT, PROD, ASSOC, TOKEN) NODE(CPPTree, NAME)
#define POSTFIX(TOK, TEXT, NAME, BASE, CAT, PROD, ASSOC, TOKEN) NODE(CPPTree, NAME)
#define INFIX(TOK, TEXT, NAME, BASE, CAT, PROD, ASSOC, TOKEN) NODE(CPPTree, NAME)
#include "operator_data.inc"
#undef NODE
	};
	ASSERT( !name_to_tag_map.empty() );
	
	for( auto p : name_to_tag_map )
	{
		tag_to_name_map[p.second] = p.first;
		
		list<string> flat_list = p.first;
		NodeTag tag = p.second;
		
		if( !node_names_root.sub_blocks.contains(flat_list.front()) )
		{
			auto sb = make_unique<NamespaceBlock>();
			node_names_root.sub_blocks[flat_list.front()] = move(sb);
		}
	
		Block *block = node_names_root.sub_blocks.at( flat_list.front() ).get();
		auto namespace_block = dynamic_cast<NamespaceBlock *>(block);
		ASSERT(namespace_block);

		if( !namespace_block->sub_blocks[flat_list.back()] ) // can create -> NULL
			namespace_block->sub_blocks.at(flat_list.back()) = make_unique<NodeBlock>();

		NodeBlock *node_block = dynamic_cast<NodeBlock *>(namespace_block->sub_blocks.at(flat_list.back()).get());
		ASSERT( node_block );
		node_block->tag = tag;		
	}

#define NODE(NS, NAME) tag_to_node_map[NodeTag::NS##_##NAME] = MakeTreeNode<NS::NAME>();
#include "node_names.inc"	
#define PREFIX(TOK, TEXT, NAME, BASE, CAT, PROD, ASSOC, TOKEN) NODE(CPPTree, NAME)
#define POSTFIX(TOK, TEXT, NAME, BASE, CAT, PROD, ASSOC, TOKEN) NODE(CPPTree, NAME)
#define INFIX(TOK, TEXT, NAME, BASE, CAT, PROD, ASSOC, TOKEN) NODE(CPPTree, NAME)
#include "operator_data.inc"
#undef NODE

	for( pair p : tag_to_node_map )
	{		
		try {		
			string keyword = p.second->GetKeyword(Syntax::Policy());
			keyword_to_tag_map.insert( pair(keyword, p.first) );
		} catch( Syntax::UnimplementedKeyword & ) {}			
	}
}

string Trace(const NodeTag &tag)
{
	list<string> parts = AvailableNodeData().GetTagToNameMap().at(tag);
	return Join(parts, "::");			
}



AvailableNodeData::NameToTagMapType AvailableNodeData::name_to_tag_map;
AvailableNodeData::TagToNameMapType AvailableNodeData::tag_to_name_map;
AvailableNodeData::NamespaceBlock AvailableNodeData::node_names_root;

AvailableNodeData::TagToNodeMapType AvailableNodeData::tag_to_node_map;
AvailableNodeData::KeywordToTagMapType AvailableNodeData::keyword_to_tag_map;
