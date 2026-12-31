#include "vn_commands.hpp"

#include "helpers/transformation.hpp"
#include "tree/typeof.hpp"
#include "common/trace.hpp"
#include "common/read_args.hpp"
#include "tree/type_data.hpp"
#include "tree/misc.hpp"
#include "tree/scope.hpp"
#include "tree/node_names.hpp"
#include "vn_step.hpp"
#include "vn_actions.hpp"
#include "vn_recogniser.hpp"
#include "vn_script.hpp"
#include "agents/embedded_scr_agent.hpp"
#include "vn/lang/vn_lang.ypp.hpp"
#include "vn/lang/vn_lang.lpp.hpp"
#include "vn/lang/vn_lang.location.hpp"

#include <iostream>
#include <fstream>
#include <filesystem>

#define ELIMINATE_STEP_NUMBER

using namespace VN;

//////////////////////////// Command ///////////////////////////////

Command::Command( any loc_ ) :
	loc( loc_ )
{
}


Command::~Command()
{
}


void Command::OnParseImmediate( list<shared_ptr<VN::Command>> &commands, VNLangActions *, VNLangRecogniser * )
{
	commands.push_back( shared_from_this() );
}


TreePtr<Node> Command::OnParseEmbedded( TreePtr<Node> node, VNLangActions *vn )
{
	if( node )
		throw YY::VNLangParser::syntax_error(
		     any_cast<YY::VNLangParser::location_type>(loc), 
		     "Unexpected pattern before " + DiagQuote(Traceable::TypeIdName( *this )));
	return node; 
}


void Command::Execute(const ScriptKit &kit) const
{
}

//////////////////////////// DesignationCommand ///////////////////////////////

DesignationCommand::DesignationCommand( shared_ptr<Gnomon> gnomon_, any loc_ ) :
	Command(loc_),
	gnomon( gnomon_ )
{
}


void DesignationCommand::OnParseImmediate( list<shared_ptr<VN::Command>> &commands, VNLangActions *, VNLangRecogniser *recogniser )
{
	recogniser->AddGnomon( gnomon );
}


string DesignationCommand::GetTrace() const
{
	return "DesignationCommand";
}

//////////////////////////// EngineCommand ///////////////////////////////

EngineCommand::EngineCommand( TreePtr<Node> stem_, any loc_ ) :
	Command(loc_),
	stem( stem_ )
{
	ASSERT(stem);
}


TreePtr<Node> EngineCommand::OnParseEmbedded( TreePtr<Node> node, VNLangActions *vn )
{
	if( !node )
		throw YY::VNLangParser::syntax_error(
		     any_cast<YY::VNLangParser::location_type>(loc), 
		     "A through-pattern must be provided as the command before the first ꩜ command");
	auto embedded = MakeTreeNode<EmbeddedSCRAgent>(stem, stem);			
	embedded->through = node;
	return embedded;	
}


void EngineCommand::Execute(const ScriptKit &kit) const
{
	kit.vn_script->AddStep( kit, stem );
}


TreePtr<Node> EngineCommand::GetPattern() const // TODO drop?
{
	return stem;
}


string EngineCommand::GetTrace() const
{
	return "EngineCommand stem: " + stem.GetTrace();
}

//////////////////////////// DesignationUsage ///////////////////////////////

DesignationUsage::DesignationUsage( wstring name_, any loc ) :
	Command(loc),
	name( name_ )
{
}


TreePtr<Node> DesignationUsage::OnParseEmbedded( TreePtr<Node> node, VNLangActions *vn )
{
		throw YY::VNLangParser::syntax_error(
	     any_cast<YY::VNLangParser::location_type>(loc), 
	     "Command designations only used at top level");
}		


string DesignationUsage::GetTrace() const
{
	return "DesignationUsage: " + ToASCII(name);
}

//////////////////////////// PatternCommand ///////////////////////////////

PatternCommand::PatternCommand( TreePtr<Node> pattern_, any loc_ ) :
	Command(loc_),
	pattern( pattern_ )
{
	// pattern can be NULL (i.e. singular wildcard)
}


TreePtr<Node> PatternCommand::OnParseEmbedded( TreePtr<Node> node, VNLangActions *vn )
{
	if( node )
		throw YY::VNLangParser::syntax_error(
		     any_cast<YY::VNLangParser::location_type>(loc), 
		     "Unexpected pair of patterns in command sequence");
	return pattern; 
}


string PatternCommand::GetTrace() const
{
	return "PatternCommand: " + Trace(pattern);
}


//////////////////////////// AttributeCommand ///////////////////////////////

AttributeCommand::AttributeCommand( any loc_ ) :
	Command(loc_)
{
}


TreePtr<Node> AttributeCommand::OnParseEmbedded( TreePtr<Node> node, VNLangActions *vn )
{
	throw YY::VNLangParser::syntax_error(
	     any_cast<YY::VNLangParser::location_type>(loc), 
	     "Attribute command may only be used at top level");	
}


void AttributeCommand::Execute(const ScriptKit &kit) const
{
	// The only thing we can do with attributes is to set the lowering-for-render flag
	// which marks the step as still to be run when using -q...+
	kit.vn_script->SetLoweringForRenderStep();
}


string AttributeCommand::GetTrace() const
{
	return "AttributeCommand";
}

