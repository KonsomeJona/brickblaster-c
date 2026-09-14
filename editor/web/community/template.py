"""Generate a standalone CloudFormation stack, without touching the archive site."""
import json
from pathlib import Path

r = {}
r['Levels'] = {'Type': 'AWS::DynamoDB::Table', 'DeletionPolicy': 'Retain', 'UpdateReplacePolicy': 'Retain',
 'Properties': {'BillingMode': 'PAY_PER_REQUEST',
 'AttributeDefinitions': [{'AttributeName': n, 'AttributeType': 'S'} for n in ['pk', 'sk']],
 'KeySchema': [{'AttributeName': 'pk', 'KeyType': 'HASH'}, {'AttributeName': 'sk', 'KeyType': 'RANGE'}],
 'SSESpecification': {'SSEEnabled': True}, 'PointInTimeRecoverySpecification': {'PointInTimeRecoveryEnabled': True}}}
r['Role'] = {'Type': 'AWS::IAM::Role', 'Properties': {
 'AssumeRolePolicyDocument': {'Version': '2012-10-17', 'Statement': [{'Effect': 'Allow', 'Principal': {'Service': 'lambda.amazonaws.com'}, 'Action': 'sts:AssumeRole'}]},
 'ManagedPolicyArns': ['arn:aws:iam::aws:policy/service-role/AWSLambdaBasicExecutionRole'],
 'Policies': [{'PolicyName': 'OwnLevelsOnly', 'PolicyDocument': {'Version': '2012-10-17', 'Statement': [
 {'Effect': 'Allow', 'Action': ['dynamodb:GetItem', 'dynamodb:PutItem', 'dynamodb:Query'], 'Resource': {'Fn::GetAtt': ['Levels', 'Arn']}}]}}]}}
r['Function'] = {'Type': 'AWS::Lambda::Function', 'Properties': {
 'Runtime': 'python3.13', 'Handler': 'index.handler', 'Architectures': ['arm64'], 'Timeout': 10, 'MemorySize': 256,
 'Role': {'Fn::GetAtt': ['Role', 'Arn']},
 'Environment': {'Variables': {'TABLE_NAME': {'Ref': 'Levels'}}},
 'Code': {'ZipFile': Path(__file__).with_name('handler.py').read_text()}}}
r['Logs'] = {'Type': 'AWS::Logs::LogGroup', 'Properties': {
 'LogGroupName': {'Fn::Sub': '/aws/lambda/${Function}'}, 'RetentionInDays': 14}}
# Anonymous public files: allow browser clients on itch.io's asset CDN as well as the main site.
# No cookies or credentialed requests are accepted.
r['Api'] = {'Type': 'AWS::ApiGatewayV2::Api', 'Properties': {'Name': 'BrickBlaster public levels', 'ProtocolType': 'HTTP',
 'CorsConfiguration': {'AllowOrigins': ['*'],
 'AllowMethods': ['GET', 'POST', 'OPTIONS'], 'AllowHeaders': ['content-type'],
 'ExposeHeaders': ['content-disposition'], 'MaxAge': 3600}}}
r['Integration'] = {'Type': 'AWS::ApiGatewayV2::Integration', 'Properties': {
 'ApiId': {'Ref': 'Api'}, 'IntegrationType': 'AWS_PROXY', 'PayloadFormatVersion': '2.0',
 'IntegrationUri': {'Fn::GetAtt': ['Function', 'Arn']}}}
for name, route in [('ListRoute', 'GET /levels'), ('DownloadRoute', 'GET /levels/{id}'), ('ShareRoute', 'POST /levels'), ('MetadataRoute', 'GET /levels/{id}/metadata')]:
 r[name] = {'Type': 'AWS::ApiGatewayV2::Route', 'Properties': {
 'ApiId': {'Ref': 'Api'}, 'RouteKey': route, 'Target': {'Fn::Join': ['/', ['integrations', {'Ref': 'Integration'}]]}}}
r['Stage'] = {'Type': 'AWS::ApiGatewayV2::Stage', 'DependsOn': ['ListRoute', 'DownloadRoute', 'ShareRoute', 'MetadataRoute'], 'Properties': {
 'ApiId': {'Ref': 'Api'}, 'StageName': '$default', 'AutoDeploy': True,
 'DefaultRouteSettings': {'ThrottlingBurstLimit': 20, 'ThrottlingRateLimit': 10},
 'RouteSettings': {'POST /levels': {'ThrottlingBurstLimit': 2, 'ThrottlingRateLimit': 0.5}}}}
r['Permission'] = {'Type': 'AWS::Lambda::Permission', 'Properties': {
 'Action': 'lambda:InvokeFunction', 'FunctionName': {'Ref': 'Function'}, 'Principal': 'apigateway.amazonaws.com',
 'SourceArn': {'Fn::Sub': 'arn:${AWS::Partition}:execute-api:${AWS::Region}:${AWS::AccountId}:${Api}/*/*'}}}
print(json.dumps({'AWSTemplateFormatVersion': '2010-09-09', 'Description': 'BrickBlaster public level library',
 'Resources': r, 'Outputs': {'ApiUrl': {'Value': {'Fn::GetAtt': ['Api', 'ApiEndpoint']}},
 'TableName': {'Value': {'Ref': 'Levels'}}}}, indent=2))
