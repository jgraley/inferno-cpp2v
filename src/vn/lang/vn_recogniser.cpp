#include "vn_recogniser.hpp"

#include "tree/cpptree.hpp"
#include "tree/localtree.hpp"
#include "helpers/transformation.hpp"
#include "tree/typeof.hpp"
#include "common/trace.hpp"
#include "common/read_args.hpp"
#include "tree/type_data.hpp"
#include "helpers/walk.hpp"
#include "helpers/simple_duplicate.hpp"
#include "tree/misc.hpp"
#include "tree/scope.hpp"
#include "sort_decls.hpp"
#include "vn/agents/all.hpp"
#include "tree/node_names.hpp"
#include "vn_commands.hpp"
#include "vn_actions.hpp"

#include <iostream>
#include <fstream>
#include <cctype>

using namespace CPPTree; 
using namespace VN;
using namespace reflex;

///////////////////////////////// DesignationGnomon //////////////////////////////////

DesignationGnomon::DesignationGnomon( std::wstring name_, TreePtr<Node> node_, Syntax::Token token_ ) : 
	name( name_ ),
	node( node_ ),
	token( token_ )
{
	ASSERT( !name.empty() );
	// Pattern can be NULL for eg singular wildcard
}


string DesignationGnomon::GetTrace() const
{
	return "🏷 " + ToASCII(name) + " " + Trace(node) + "(" + Trace((unsigned)any_cast<YY::VNLangParser::token::token_kind_type>(token)) + ")";
}
	
///////////////////////////////// CommandDesignationGnomon //////////////////////////////////

CommandDesignationGnomon::CommandDesignationGnomon( std::wstring name_, list<shared_ptr<VN::Command>> commands_ ) : 
	name( name_ ),
	commands( commands_ )
{
	ASSERT( !name.empty() );
	// Pattern can be NULL for eg singular wildcard
}


string CommandDesignationGnomon::GetTrace() const
{
	return "🏷 " + ToASCII(name) + " " + Trace(commands);
}
	
	
const list<shared_ptr<VN::Command>> &CommandDesignationGnomon::GetCommands() const 
{
	return commands;
}

///////////////////////////////// TransformNameScopeGnomon //////////////////////////////////

string TransformNameScopeGnomon::GetMessageText() const
{
	return "transformation name scope";
}

///////////////////////////////// DesignationScopeGnomon //////////////////////////////////

string DesignationScopeGnomon::GetMessageText() const
{
	return "designation scope";
}

///////////////////////////////// VNLangRecogniser //////////////////////////////////

VNLangRecogniser::VNLangRecogniser( VNLangActions *actions_ ) :
	actions(actions_),
    top_level_keep_alive( make_shared<DesignationScopeGnomon>() )
{
	// Provide a top level scope for designations
	designation_scope_gnomons.Push( top_level_keep_alive );
}


void VNLangRecogniser::AddGnomon( shared_ptr<Gnomon> gnomon )
{
	ASSERT( gnomon );
	auto top = designation_scope_gnomons.TryLockTop();
	ASSERT( top );		
	// TODO check if adding a name already there, that the gnomon matches and then don't do anything
	if( auto dsg = dynamic_pointer_cast<DesignationScopeGnomon>(gnomon) )
		designation_scope_gnomons.Push( dsg );
	else if( auto dg = dynamic_pointer_cast<const DesignationGnomon>(gnomon) )
		top->designation_gnomons.insert( make_pair( dg->name, dg ) );
	else if( auto cdg = dynamic_pointer_cast<const CommandDesignationGnomon>(gnomon) )
		top->command_designation_gnomons.insert( make_pair( cdg->name, cdg ) );
	else 
		ASSERT(false)("Recogniser doesn't know about gnomon: ")(*gnomon);
}


YY::VNLangParser::symbol_type VNLangRecogniser::OnUnquotedLexeme(string text, Syntax::Location loc) const
{
	return Recognise( ToUnicode(text), true, loc );
}


YY::VNLangParser::symbol_type VNLangRecogniser::OnUnquotedLexeme(wstring text, Syntax::Location loc) const
{
	return Recognise( text, false, loc );
}


YY::VNLangParser::symbol_type VNLangRecogniser::OnExplicitLexeme(wstring text, Syntax::Location loc) const
{
	TreePtr<Node> node = CreateNodeFromName( ToASCII(text.substr(1)), loc );
	
	Syntax::Token token_kind;
	try
	{
		token_kind = node->GetSignifierToken();		
		// There's a keyword token for this node, so give it to the parser to parse as short-form
		// See Render::GetKeyword()
	}
	catch( Syntax::UnimplementedToken & )
	{
		// There's no keyword token, so produce explicit token for long-form parsing
		token_kind = node->GetExplicitToken();		
	}
	return YY::VNLangParser::symbol_type( any_cast<YY::VNLangParser::token::token_kind_type>(token_kind), 
	                                      std::move(node), 
	                                      any_cast<YY::VNLangParser::location_type>(loc) );		
}


YY::VNLangParser::symbol_type VNLangRecogniser::OnIdByNameLexeme(wstring text, Syntax::Location loc) const
{
	TreePtr<Node> node = CreateNodeFromName( ToASCII(text.substr(1)), loc );
	Syntax::Token token_kind = node->GetIdByNameToken();		

	NodeTag tag = AvailableNodeData().GetTagOfNode(node);	
	auto m = AvailableNodeData().GetTagToNameMap();
	auto l = m.at(tag);
	string idt_ns = l.front();
	string idt_name = l.back();	
	ASSERT( !idt_name.empty() ); // internal error because we get a NodeTag 
	TreePtr<Node> ibn_node = IdentifierByNameAgent::TryMakeFromDestignatedType( idt_ns, idt_name );
	if( !ibn_node )
		throw YY::VNLangParser::syntax_error(
		    any_cast<YY::VNLangParser::location_type>(loc),
			"Supplied name is not recognised as a final specific identifier type: "+Join(l, "::"));

	return YY::VNLangParser::symbol_type( any_cast<YY::VNLangParser::token::token_kind_type>(token_kind), 
	                                      std::move(ibn_node), 
	                                      any_cast<YY::VNLangParser::location_type>(loc) );		
}


YY::VNLangParser::symbol_type VNLangRecogniser::OnIdBuilderLexeme(wstring text, Syntax::Location loc) const
{
	TreePtr<Node> node = CreateNodeFromName( ToASCII(text.substr(1)), loc );
	Syntax::Token token_kind = node->GetIdBuilderToken();		
	
	NodeTag tag = AvailableNodeData().GetTagOfNode(node);	
	auto m = AvailableNodeData().GetTagToNameMap();
	auto l = m.at(tag);
	string idt_ns = l.front();
	string idt_name = l.back();	
	ASSERT( !idt_name.empty() ); // internal error because we get a NodeTag 
	TreePtr<Node> bia_node = BuildIdentifierAgent::TryMakeFromDestignatedType( idt_ns, idt_name ); // TODO don't set format this way. Instead, create the node and then us PP eg with OnArgs() etc. But first switch to Argumentation.
	if( !bia_node )
		throw YY::VNLangParser::syntax_error(
		    any_cast<YY::VNLangParser::location_type>(loc),
			"Supplied name is not recognised as a final specific identifier type: "+Join(l, "::"));

	return YY::VNLangParser::symbol_type( any_cast<YY::VNLangParser::token::token_kind_type>(token_kind), 
	                                      std::move(bia_node), 
	                                      any_cast<YY::VNLangParser::location_type>(loc) );		
}


YY::VNLangParser::symbol_type VNLangRecogniser::OnTransformLexeme(wstring text, Syntax::Location loc) const
{
	
	string ascii_text = ToASCII(text.substr(1));
	Transformation *t = TryGetTransformationInstanceByName(ascii_text);
	
	if( !t )
		throw YY::VNLangParser::syntax_error( any_cast<YY::VNLangParser::location_type>(loc),
			  SSPrintf("Unrecognised transform: %s", DiagQuote(text).c_str()) ); 
		
	TreePtr<Node> node = MakeTreeNode<TransformOfAgent>(t);

	Syntax::Token token_kind = node->GetSignifierToken();

	return YY::VNLangParser::symbol_type( any_cast<YY::VNLangParser::token::token_kind_type>(token_kind), 
	                                      std::move(node), 
	                                      any_cast<YY::VNLangParser::location_type>(loc) );		
}


YY::VNLangParser::symbol_type VNLangRecogniser::OnAnyNodeLexeme(Syntax::Location loc) const
{
	shared_ptr<const ScopeGnomon> spg = actions->TryGetTopScopeGnomon();
	if( auto rspg = dynamic_pointer_cast<const RegularScopeGnomon>(spg) )
	{
		if( TreePtr<Record>::DynamicCast( rspg->GetNode() ) )
			return YY::VNLangParser::make_ANY_NODE_IN_RECORD(any_cast<YY::VNLangParser::location_type>(loc));
		else if( TreePtr<Compound>::DynamicCast( rspg->GetNode() ) )
			return YY::VNLangParser::make_ANY_NODE_IN_COMPOUND(any_cast<YY::VNLangParser::location_type>(loc));
		else 
			return YY::VNLangParser::make_ANY_NODE_IN_OTHER(any_cast<YY::VNLangParser::location_type>(loc));
	}
	else if( auto rspg = dynamic_pointer_cast<const ParamsOrDIScopeGnomon>(spg) )
	{
		return YY::VNLangParser::make_ANY_NODE_IN_PARAMS(any_cast<YY::VNLangParser::location_type>(loc));		
	}
	else
	{
		return YY::VNLangParser::make_ANY_NODE_IN_OTHER(any_cast<YY::VNLangParser::location_type>(loc));
	}
}


TreePtr<Node> VNLangRecogniser::CreateNodeFromName(string text, Syntax::Location loc) const
{
	list<string> parts = Split(text, "::");
	const AvailableNodeData::NamespaceBlock *namespace_block = AvailableNodeData().GetNodeNamesRoot();
	ASSERT( namespace_block ); // Internal error: no root block

	// If the first part won't match, try the default namespace
	if( !namespace_block->sub_blocks.contains(parts.front()) ) 
	{
		const ANDBlock *default_block = namespace_block->sub_blocks.at(DEFAULT_NODE_NAMESPACE).get();
		if( auto nsb = dynamic_cast<const AvailableNodeData::NamespaceBlock *>(default_block) )
			namespace_block = nsb;				
		else
			ASSERTFAIL("bad default andata block");		
	}

	for( string part : parts )
	{
		if( !namespace_block->sub_blocks.contains(part) )
			throw YY::VNLangParser::syntax_error( any_cast<YY::VNLangParser::location_type>(loc),
				SSPrintf("Unrecognised %s in explicit name", DiagQuote(part).c_str() ) ); 

		const ANDBlock *sub_block = namespace_block->sub_blocks.at(part).get();
		if( auto lb = dynamic_cast<const AvailableNodeData::NodeBlock *>(sub_block) )
		{
			ASSERT(lb->tag)("NodeBlock ")(*lb)(" has no tag, so cannot create a node from it");
			return (TreePtr<Node>)AvailableNodeData().MakeNode( lb->tag.value() );
		}
		else if( auto nsb = dynamic_cast<const AvailableNodeData::NamespaceBlock *>(sub_block) )
			namespace_block = nsb;				
		else
			ASSERT(false)("bad andata block ")(part)(" in ")(text);
	}
	throw YY::VNLangParser::syntax_error( any_cast<YY::VNLangParser::location_type>(loc),
	    SSPrintf("Explicit %s only specifies a node namespace, not an actual node", DiagQuote(text).c_str() ) ); 
	
}


YY::VNLangParser::symbol_type VNLangRecogniser::Recognise(wstring text, bool ascii, Syntax::Location loc) const
{
	try	{
		return RecogniseKeyword( text, ascii, loc );
	} catch( Unrecognised& ) {}	
		
	try	{
		return RecogniseDesignation( text, loc );
	} catch( Unrecognised& ) {}
		
	// We don't recognise it, so it must be new
	if( ascii )
         return YY::VNLangParser::make_NEW_ASCII_NAME(ToASCII(text), any_cast<YY::VNLangParser::location_type>(loc));
    else
         return YY::VNLangParser::make_NEW_UNICODE_NAME(text, any_cast<YY::VNLangParser::location_type>(loc));
}


YY::VNLangParser::symbol_type VNLangRecogniser::RecogniseKeyword(wstring text, bool ascii, Syntax::Location loc) const
{
	string ascii_text = ToASCII(text);

	optional<NodeTag> tag = AvailableNodeData().TryGetByKeywordIfToken( ascii_text );
	if( !tag )
		throw Unrecognised();
	TreePtr<Node> node = (TreePtr<Node>)AvailableNodeData().MakeNode( tag.value() );
	return YY::VNLangParser::symbol_type( any_cast<YY::VNLangParser::token::token_kind_type>(node->GetSignifierToken()), 
	                                      std::move(node), 
	                                      any_cast<YY::VNLangParser::location_type>(loc) );
}


YY::VNLangParser::symbol_type VNLangRecogniser::RecogniseDesignation(wstring text, Syntax::Location loc) const
{
	shared_ptr<const DesignationGnomon> designation_gnomon;
	// Search the scopes, innermost first
	designation_scope_gnomons.For( [&](shared_ptr<DesignationScopeGnomon> dsg)
	{
		if( dsg->designation_gnomons.contains(text) )	
		{
			designation_gnomon = dsg->designation_gnomons.at(text);
			LLBreak();
		}
	} );
	if( !designation_gnomon )	
		throw Unrecognised();
	
	TreePtr<Node> node = designation_gnomon->node;
	
	// The designation_gnomon->token is based on syntax in particular and there's no expectation
	// that the node should know what it should be. It's a parser -> parser message in effect.
	return YY::VNLangParser::symbol_type( any_cast<YY::VNLangParser::token::token_kind_type>(designation_gnomon->token), 
	                                      std::move(node), 
	                                      any_cast<YY::VNLangParser::location_type>(loc) );
}


CommandDesignations VNLangRecogniser::CompleteFile()
{
	auto top = designation_scope_gnomons.TryLockTop();
	ASSERT( top );		
	return top->command_designation_gnomons;
	// TODO consider checking that designation_gnomons is empty for concateanatability.
}

/*
string VNLangRecogniser::GetContextText() const
{
	list<string> ls;
	scope_gnomons.For( [&](const shared_ptr<const ScopeGnomon> &spg)
	{
		ls.push_back("inside "+spg->GetMessageText());
	} );
	
	return Join( ls, ", " );
}
*/

